#!/usr/bin/env python3
"""Injection de panne pour le chantier 5 — OUTIL ENSEIGNANT.

Retire a UN device le droit d'ecrire sur ses topics de telemetrie, en
laissant intacts ses evenements, son etat et ses abonnements.

Pourquoi cette panne-la. La telemetrie est publiee en QoS 0 : le broker
n'accuse rien, donc un refus ne remonte jamais au publieur. Le device
continue de publier dans le vide, sa console n'affiche rien, il ne
redemarre pas, sa connexion reste ouverte — donc son topic d'etat
continue d'annoncer `online`. Le refus n'apparait que dans le journal du
broker, et seulement en niveau debug.

Sur le tableau de bord des etudiants : les autres devices de l'ilot
publient normalement. Seul un indicateur de presence construit sur
l'absence de donnees recentes voit quelque chose.

Le nombre d'ilots et de devices n'est ecrit nulle part : le script lit ce
qui est reellement enrole sur CETTE passerelle. Avec un seul device
enrole, la panne coupe toute la telemetrie de l'ilot et devient beaucoup
plus facile a trouver — le script le signale.

    injecter-panne.py                      etat des lieux
    injecter-panne.py --injecter           muselle la cible par defaut
    injecter-panne.py --injecter --device dev-038d3c
    injecter-panne.py --programmer 90      injection dans 90 minutes
    injecter-panne.py --reparer --tous     remet tout en etat

Le mode --programmer pose un minuteur systemd transitoire et compte en
RELATIF. L'horloge des passerelles n'est pas fiable — pas de RTC, et
systemd restaure l'heure depuis l'horodatage d'un fichier au demarrage.
Une heure absolue ferait partir la panne au mauvais moment, ou jamais.
"""

import argparse
import re
import subprocess
import sys
from pathlib import Path

ACL_DEFAUT = Path("/etc/mosquitto/devices.acl")


# --- Lecture de l'ACL --------------------------------------------------------

def decouper_strophes(lignes):
    """Renvoie [(device_id, debut, fin)] pour chaque strophe `user <id>`.

    `fin` est exclusif. Une strophe court jusqu'au `user` suivant ou
    jusqu'a la fin du fichier. Meme decoupage que retirer_bloc_acl()
    dans enroll-server.py, et pour la meme raison : on ne partage pas un
    module entre deux scripts installes dans /usr/local/bin.
    """
    debuts = [
        (i, m.group(1))
        for i, ligne in enumerate(lignes)
        if (m := re.match(r"^\s*user\s+(\S+)\s*$", ligne))
    ]
    strophes = []
    for rang, (i, device_id) in enumerate(debuts):
        fin = debuts[rang + 1][0] if rang + 1 < len(debuts) else len(lignes)
        strophes.append((device_id, i, fin))
    return strophes


def ligne_telemetrie(lignes, debut, fin, device_id):
    """Indice de la ligne `topic write tel/<id>/#`, commentee ou non."""
    motif = re.compile(rf"^\s*#?\s*topic\s+write\s+tel/{re.escape(device_id)}/#\s*$")
    for i in range(debut, fin):
        if motif.match(lignes[i]):
            return i
    return None


def est_muselee(ligne):
    return ligne.lstrip().startswith("#")


def inventaire(chemin):
    """[(device_id, muselee, indice_ligne)] pour tous les devices enroles."""
    lignes = chemin.read_text().splitlines(keepends=True)
    resultat = []
    for device_id, debut, fin in decouper_strophes(lignes):
        i = ligne_telemetrie(lignes, debut, fin, device_id)
        resultat.append((device_id, i is not None and est_muselee(lignes[i]), i))
    return lignes, resultat


# --- Choix de la cible -------------------------------------------------------

def museables(devices):
    """Ceux qui ont une ligne d'ecriture tel/, donc qui sont museables.

    Ecarte l'utilisateur `bridge`, qui a un `topic write #` global et pas
    de ligne de telemetrie nominative. Sans ce filtrage, la cible par
    defaut tombait sur le pont des qu'un seul device etait enrole — ce
    qu'un banc d'essai a trouve avant la salle.
    """
    return [(d, m, i) for d, m, i in devices if i is not None]


def cible_par_defaut(devices):
    """Le device du milieu, par ordre alphabetique.

    Ni le premier ni le dernier : les deux que l'on regarde d'abord quand
    on ouvre un fichier ou une liste. Deterministe, donc reproductible
    d'un ilot a l'autre et d'une annee sur l'autre.
    """
    noms = sorted(d for d, _, _ in museables(devices))
    return noms[(len(noms) - 1) // 2] if noms else None


# --- Actions -----------------------------------------------------------------

def recharger_broker(simuler):
    if simuler:
        print("  (rechargement du broker simule)")
        return True
    r = subprocess.run(
        ["systemctl", "reload", "mosquitto"],
        capture_output=True, text=True,
    )
    if r.returncode != 0:
        print(f"  ECHEC du rechargement : {r.stderr.strip()}", file=sys.stderr)
        return False
    return True


def agir(chemin, device_id, museler, simuler):
    lignes, devices = inventaire(chemin)
    connus = {d: (m, i) for d, m, i in devices}

    if device_id not in connus:
        print(f"Device inconnu : {device_id}", file=sys.stderr)
        print(f"Enroles : {', '.join(sorted(connus)) or 'aucun'}", file=sys.stderr)
        return 1

    deja, indice = connus[device_id]
    if indice is None:
        print(f"{device_id} n'a pas de ligne d'ecriture tel/ — rien a faire.")
        return 1

    verbe = "muselee" if museler else "retablie"
    if deja == museler:
        print(f"{device_id} : telemetrie deja {verbe}, rien a changer.")
        return 0

    ligne = lignes[indice]
    if museler:
        lignes[indice] = "#" + ligne.lstrip()
    else:
        lignes[indice] = re.sub(r"^\s*#\s*", "", ligne)

    chemin.write_text("".join(lignes))
    print(f"{device_id} : telemetrie {verbe}.")
    return 0 if recharger_broker(simuler) else 1


def afficher_etat(chemin):
    _, devices = inventaire(chemin)
    if not devices:
        print("Aucun device enrole sur cette passerelle.")
        return 1

    print(f"{len(museables(devices))} device(s) museable(s) :\n")
    for device_id, muselee, indice in sorted(devices):
        if indice is None:
            marque = "PAS DE LIGNE tel/"
        else:
            marque = "MUSELE" if muselee else "ok"
        print(f"  {device_id:<16} {marque}")

    muets = [d for d, m, _ in devices if m]
    print()
    if muets:
        print(f"Panne en cours sur : {', '.join(sorted(muets))}")
    else:
        print(f"Aucune panne en cours. Cible par defaut : {cible_par_defaut(devices)}")

    if len(museables(devices)) == 1:
        print()
        print("ATTENTION : un seul device enrole. La panne coupera toute la")
        print("telemetrie de l'ilot, ce qui la rend bien plus facile a trouver")
        print("qu'avec plusieurs devices dont un seul se tait.")
    return 0


UNITE = "injection-panne"


def programmer(minutes, device_id, chemin, simuler):
    """Minuteur transitoire systemd.

    Pas `at` : le paquet n'est pas installe sur les passerelles, et une
    fois eth0 en statique sans passerelle par defaut, plus rien ne
    s'installe. systemd-run fait partie de systemd, donc il est la.
    """
    moi = Path(sys.argv[0]).resolve()
    argv = [str(moi), "--injecter", "--fichier", str(chemin)]
    if device_id:
        argv += ["--device", device_id]

    commande = [
        "systemd-run",
        f"--on-active={minutes}min",
        f"--unit={UNITE}",
        "--description=Chantier 5 — injection de panne",
        *argv,
    ]

    if simuler:
        print("Commande qui serait lancee :")
        print("  " + " ".join(commande))
        return 0

    r = subprocess.run(commande, capture_output=True, text=True)
    if r.returncode != 0:
        print(f"ECHEC de la programmation : {r.stderr.strip()}", file=sys.stderr)
        print(f"Un minuteur {UNITE} existe peut-etre deja :", file=sys.stderr)
        print(f"  systemctl stop {UNITE}.timer", file=sys.stderr)
        return 1

    print(f"Injection programmee dans {minutes} minutes.")
    print("  " + " ".join(argv))
    print()
    print(f"Verifier :  systemctl list-timers {UNITE}.timer")
    print(f"Annuler  :  systemctl stop {UNITE}.timer")
    print()
    print("Le decompte est relatif : il ne depend pas de l'heure de la")
    print("passerelle, qui n'est pas fiable.")
    return 0


# --- Entree ------------------------------------------------------------------

def main():
    p = argparse.ArgumentParser(
        description="Injection de panne du chantier 5 (outil enseignant).",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog=__doc__,
    )
    p.add_argument("--injecter", action="store_true", help="museler la telemetrie")
    p.add_argument("--reparer", action="store_true", help="retablir la telemetrie")
    p.add_argument("--tous", action="store_true", help="avec --reparer : tous les devices")
    p.add_argument("--device", metavar="ID", help="cible explicite")
    p.add_argument("--programmer", type=int, metavar="MINUTES",
                   help="injecter dans N minutes, en relatif, via at")
    p.add_argument("--fichier", type=Path, default=ACL_DEFAUT,
                   help=argparse.SUPPRESS)
    p.add_argument("--simuler", action="store_true", help=argparse.SUPPRESS)
    args = p.parse_args()

    if not args.fichier.exists():
        print(f"Fichier ACL introuvable : {args.fichier}", file=sys.stderr)
        print("Le provisioning est-il installe sur cette passerelle ?", file=sys.stderr)
        return 2

    if args.injecter and args.reparer:
        print("--injecter et --reparer s'excluent.", file=sys.stderr)
        return 2

    if args.programmer is not None:
        return programmer(args.programmer, args.device, args.fichier, args.simuler)

    if not args.injecter and not args.reparer:
        return afficher_etat(args.fichier)

    if args.reparer and args.tous:
        _, devices = inventaire(args.fichier)
        muets = [d for d, m, _ in devices if m]
        if not muets:
            print("Aucune panne en cours.")
            return 0
        code = 0
        for device_id in sorted(muets):
            code |= agir(args.fichier, device_id, False, args.simuler)
        return code

    device_id = args.device
    if not device_id:
        _, devices = inventaire(args.fichier)
        device_id = cible_par_defaut(devices)
        if not device_id:
            print("Aucun device enrole — rien a museler.", file=sys.stderr)
            return 1
        print(f"Cible par defaut : {device_id}")

    return agir(args.fichier, device_id, args.injecter, args.simuler)


if __name__ == "__main__":
    sys.exit(main())
