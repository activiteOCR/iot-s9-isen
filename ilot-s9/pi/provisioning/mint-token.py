#!/usr/bin/env python3
"""
mint-token.py — Frappe un jeton d'enrolement

    sudo ./mint-token.py                 un jeton, valable 1 heure
    sudo ./mint-token.py -n 4 -m 30      quatre jetons, 30 minutes
    sudo ./mint-token.py --liste         etat des jetons
    sudo ./mint-token.py --revoquer dev-038d3c

Le jeton est ce que le telephone ecrira dans le tag NFC du device. Il ne
vaut qu'une fois et il expire : c'est ce qui fait la difference entre un
secret qui circule et un secret qui compromet la flotte.
"""

import argparse
import json
import re
import secrets
import subprocess
import time
from pathlib import Path

JETONS = Path("/var/lib/ilot/jetons.json")
MOSQUITTO_PASSWD = Path("/etc/mosquitto/devices.passwd")
MOSQUITTO_ACL = Path("/etc/mosquitto/devices.acl")
HOSTAPD = Path("/etc/hostapd/hostapd.conf")

# Alphabet destine a etre RECOPIE A LA MAIN, debout devant une carte, dans
# une application mobile. D'ou les trois contraintes :
#
#   - pas de 0/O ni de 1/I/L : les confusions de lecture les plus
#     frequentes, et personne ne saura laquelle des deux essayer
#   - pas de U : evite les mots malheureux tires au hasard
#   - pas de separateur (ni tiret, ni underscore) : un double-clic dans un
#     terminal selectionne mot par mot et s'arrete au tiret. Un jeton
#     coupe en deux donne un refus "jeton inconnu" parfaitement trompeur,
#     qui envoie l'etudiant chercher une panne la ou il n'y en a pas.
#
# 30 caracteres sur 12 positions : environ 59 bits, hors de portee d'une
# tentative a l'aveugle pendant la duree de vie du jeton.
ALPHABET = "23456789ABCDEFGHJKMNPQRSTVWXYZ"
LONGUEUR = 12


def charger():
    return json.loads(JETONS.read_text()) if JETONS.exists() else {}


def enregistrer(d):
    JETONS.parent.mkdir(parents=True, exist_ok=True)
    tmp = JETONS.with_suffix(".tmp")
    tmp.write_text(json.dumps(d, indent=2))
    tmp.replace(JETONS)


def ssid_de_l_ilot():
    """Lit le SSID reellement diffuse plutot que de le supposer.

    Un numero d'ilot code en dur dans l'aide finit toujours par etre faux
    sur quatre passerelles sur cinq.
    """
    try:
        for ligne in HOSTAPD.read_text().splitlines():
            if ligne.startswith("ssid="):
                return ligne.split("=", 1)[1].strip()
    except OSError:
        pass
    return "<SSID de l'ilot>"


def frapper(nombre, minutes):
    base = charger()
    neufs = []
    maintenant = time.time()
    for _ in range(nombre):
        jeton = "".join(secrets.choice(ALPHABET) for _ in range(LONGUEUR))
        base[jeton] = {
            "cree_le": maintenant,
            "expire_le": maintenant + minutes * 60,
            "consomme_le": None,
            "device_id": None,
        }
        neufs.append(jeton)
    enregistrer(base)

    print(f"\n{nombre} jeton(s), valables {minutes} minutes :\n")
    for j in neufs:
        print(f"  {j}")

    reference = neufs[0] if nombre == 1 else "<un des jetons ci-dessus>"
    print("\nA ecrire dans le tag NFC du device, avec le SSID et la cle.")
    print("Format NDEF attendu par le firmware (texte, une paire par ligne) :\n")
    print(f"  ssid={ssid_de_l_ilot()}")
    print("  psk=<cle de l'ilot>")
    print(f"  token={reference}\n")
    print("La casse, les espaces et les tirets sont ignores a la reception :")
    print("un jeton recopie en minuscules ou espace par groupes fonctionne.\n")


def lister():
    base = charger()
    if not base:
        print("Aucun jeton.")
        return
    maintenant = time.time()
    print(f"\n{'jeton':<16} {'etat':<12} {'device':<14} restant")
    print("-" * 56)
    for j, e in sorted(base.items(), key=lambda kv: kv[1]["cree_le"]):
        if e["consomme_le"]:
            etat, restant = "consomme", "-"
        elif maintenant > e["expire_le"]:
            etat, restant = "expire", "-"
        else:
            etat = "valide"
            restant = f"{int((e['expire_le'] - maintenant) / 60)} min"
        print(f"{j:<16} {etat:<12} {str(e['device_id'] or '-'):<14} {restant}")
    print()


def retirer_bloc_acl(device_id):
    """Supprime la strophe ACL d'un device, si elle existe.

    Les blocs sont delimites par les lignes `user <id>` : on coupe du
    debut du bloc jusqu'au `user` suivant, ou jusqu'a la fin du fichier.
    """
    if not MOSQUITTO_ACL.exists():
        return False
    lignes = MOSQUITTO_ACL.read_text().splitlines(keepends=True)
    debut = None
    for i, ligne in enumerate(lignes):
        if re.match(rf"^\s*user\s+{re.escape(device_id)}\s*$", ligne):
            debut = i
            break
    if debut is None:
        return False
    fin = len(lignes)
    for i in range(debut + 1, len(lignes)):
        if re.match(r"^\s*user\s+\S+\s*$", lignes[i]):
            fin = i
            break
    MOSQUITTO_ACL.write_text("".join(lignes[:debut] + lignes[fin:]))
    return True


def revoquer(device_id):
    """Retire les identifiants MQTT d'un device.

    La lecon de l'etape 5 tient dans ce que ce rechargement declenche, et
    elle n'est pas celle qu'on attend.

    MQTT n'exige une verification des droits qu'a la CONNEXION. On en
    deduit naturellement qu'une session deja ouverte survit a la
    revocation. C'est faux ici : mosquitto 2.0 reevalue les clients
    connectes au rechargement et expulse ceux dont les identifiants ont
    disparu. Mesure au banc sur 2.0.21 : onze secondes entre la
    revocation et la coupure, puis des tentatives de reconnexion toutes
    les quinze secondes, refusees par CONNACK (0, 5).

    Une version anterieure ne le faisait pas, et un autre broker peut
    laisser le device publier pendant des semaines. Le delai de
    revocation est donc une propriete du broker, de sa version et de sa
    configuration — jamais du protocole. Il se mesure, il ne se deduit
    pas.
    """
    r = subprocess.run(
        ["mosquitto_passwd", "-D", str(MOSQUITTO_PASSWD), device_id],
        capture_output=True, text=True,
    )
    if r.returncode != 0:
        print(f"Echec : {r.stderr.strip() or 'device inconnu'}")
        return

    # Sans ce nettoyage, les strophes ACL s'empilent au fil des
    # re-enrolements et le fichier devient illisible pour celui qui
    # cherche a comprendre qui a le droit de publier quoi.
    if retirer_bloc_acl(device_id):
        print(f"{device_id} : identifiants et regles ACL retires.")
    else:
        print(f"{device_id} : identifiants retires (aucune regle ACL trouvee).")

    subprocess.run(["systemctl", "reload", "mosquitto"], check=False)
    print("Chronometrez l'arret effectif des publications, et lisez le journal\n"
          "du broker pour savoir ce qui l'a provoque :\n"
          f"  sudo grep -a '{device_id}' /var/log/mosquitto/mosquitto.log | tail\n"
          "Le delai depend du broker et de sa version, pas du protocole.")


def main():
    p = argparse.ArgumentParser(description=__doc__,
                                formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("-n", "--nombre", type=int, default=1)
    p.add_argument("-m", "--minutes", type=int, default=60)
    p.add_argument("--liste", action="store_true")
    p.add_argument("--revoquer", metavar="DEVICE_ID")
    a = p.parse_args()

    if a.liste:
        lister()
    elif a.revoquer:
        revoquer(a.revoquer)
    else:
        frapper(a.nombre, a.minutes)


if __name__ == "__main__":
    main()
