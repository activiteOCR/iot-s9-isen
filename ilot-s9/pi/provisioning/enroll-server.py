#!/usr/bin/env python3
"""
enroll-server.py — Service d'enrolement de l'ilot

Echange un jeton a usage unique contre des identifiants MQTT propres au
device. Tourne sur la passerelle, port 8081.

    POST /enroll   {"token": "...", "mac": "aa:bb:cc:dd:ee:ff"}
      200  {"device_id": "dev-ddeeff", "password": "..."}
      403  jeton inconnu, deja consomme ou expire

Ce que ce service incarne, et qui est le coeur du chantier :

  - le firmware ne contient plus aucun secret ; il est identique sur
    toute la flotte et peut etre publie sans risque
  - le jeton est a usage unique et expire : le voler apres coup ne sert
    a rien
  - chaque device recoit une identite PROPRE, donc revocable
    individuellement — compromettre un device ne compromet pas la flotte

Volontairement en HTTP et sans TLS : le reseau est isole et l'objectif
pedagogique est le cycle d'enrolement, pas la cryptographie du transport.
En production ce serait HTTPS avec verification du certificat serveur,
et c'est une bonne question a poser aux etudiants.
"""

import argparse
import json
import re
import secrets
import string
import subprocess
import sys
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

JETONS = Path("/var/lib/ilot/jetons.json")
MOSQUITTO_PASSWD = Path("/etc/mosquitto/devices.passwd")
MOSQUITTO_ACL = Path("/etc/mosquitto/devices.acl")

# Mot de passe alphanumerique, sans tiret ni underscore. Le firmware s'en
# moque, mais pendant le TP c'est un humain qui le recopie dans un
# mosquitto_pub : pas de quotes a poser, pas de selection tronquee par un
# double-clic. 24 caracteres sur 62 symboles, la robustesse est intacte.
ALPHABET_MDP = string.ascii_letters + string.digits
LONGUEUR_MDP = 24


# --- Stockage des jetons -----------------------------------------------------

def charger():
    if not JETONS.exists():
        return {}
    return json.loads(JETONS.read_text())


def enregistrer(d):
    JETONS.parent.mkdir(parents=True, exist_ok=True)
    tmp = JETONS.with_suffix(".tmp")
    tmp.write_text(json.dumps(d, indent=2))
    tmp.replace(JETONS)          # remplacement atomique


def normaliser(jeton):
    """Ramene a sa forme canonique un jeton recopie a la main.

    Casse, espaces, tirets et retours a la ligne sont ignores : un
    etudiant qui saisit `k7np 3rwd hj29` doit etre enrole, pas refuse par
    un detail de presentation. Un refus doit toujours vouloir dire que le
    jeton est faux, jamais qu'il est mal ecrit.
    """
    return re.sub(r"[^A-Z0-9]", "", jeton.upper())


# --- Identifiants MQTT -------------------------------------------------------

def retirer_bloc_acl(lignes, device_id):
    """Retire la strophe ACL d'un device d'une liste de lignes.

    Les blocs sont delimites par les lignes `user <id>` : on coupe du
    debut du bloc jusqu'au `user` suivant, ou jusqu'a la fin.

    (Cette fonction existe aussi dans mint-token.py. Douze lignes
    dupliquees valent mieux qu'un module partage qu'il faudrait
    installer ailleurs et rendre importable depuis /usr/local/bin.)
    """
    debut = None
    for i, ligne in enumerate(lignes):
        if re.match(rf"^\s*user\s+{re.escape(device_id)}\s*$", ligne):
            debut = i
            break
    if debut is None:
        return lignes
    fin = len(lignes)
    for i in range(debut + 1, len(lignes)):
        if re.match(r"^\s*user\s+\S+\s*$", lignes[i]):
            fin = i
            break
    return lignes[:debut] + lignes[fin:]


def creer_identifiants(device_id, mot_de_passe):
    """Inscrit le device dans le fichier de mots de passe de mosquitto et
    lui donne une ACL limitee a SES propres topics."""

    # -b : mot de passe en argument, -c absent pour ne pas ecraser le
    # fichier. Sur un device deja connu, cela remplace son mot de passe.
    subprocess.run(
        ["mosquitto_passwd", "-b", str(MOSQUITTO_PASSWD), device_id, mot_de_passe],
        check=True,
    )

    # Chaque device ne peut publier QUE sous son identifiant, et ne recoit
    # que ses propres commandes. Sans cette ACL, un device compromis
    # pourrait usurper n'importe quel autre.
    regles = (
        f"\nuser {device_id}\n"
        f"topic write tel/{device_id}/#\n"
        f"topic write evt/{device_id}/#\n"
        f"topic write st/{device_id}\n"
        f"topic read  cmd/{device_id}/#\n"
    )

    # Reecriture plutot qu'ajout : un device re-enrole (carte reflashee,
    # provisioning rejoue en seance) empilerait sinon une seconde strophe
    # identique, et le fichier deviendrait illisible pour qui cherche a
    # savoir qui a le droit de publier quoi.
    lignes = MOSQUITTO_ACL.read_text().splitlines(keepends=True) \
        if MOSQUITTO_ACL.exists() else []
    lignes = retirer_bloc_acl(lignes, device_id)
    MOSQUITTO_ACL.write_text("".join(lignes) + regles)

    # SIGHUP : mosquitto relit ses fichiers sans couper les connexions.
    subprocess.run(["systemctl", "reload", "mosquitto"], check=False)


# --- Service HTTP ------------------------------------------------------------

class Enrolement(BaseHTTPRequestHandler):

    def _repondre(self, code, charge):
        # Le saut de ligne final n'est pas cosmetique : sans lui, le
        # prompt du shell se colle a la reponse et la sortie devient
        # illisible des qu'un etudiant la copie pour demander de l'aide.
        corps = (json.dumps(charge) + "\n").encode()
        self.send_response(code)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(corps)))
        self.end_headers()
        self.wfile.write(corps)

    def do_POST(self):
        if self.path != "/enroll":
            return self._repondre(404, {"erreur": "inconnu"})

        taille = int(self.headers.get("Content-Length", 0))
        if taille > 1024:
            return self._repondre(413, {"erreur": "charge trop grande"})

        try:
            requete = json.loads(self.rfile.read(taille))
            jeton_recu = str(requete["token"])
            mac = str(requete.get("mac", ""))
        except (ValueError, KeyError):
            return self._repondre(400, {"erreur": "requete malformee"})

        base = charger()

        # On cherche d'abord la forme canonique, puis la chaine brute :
        # les jetons frappes avant le changement d'alphabet restent
        # utilisables jusqu'a leur expiration.
        cle = normaliser(jeton_recu)
        entree = base.get(cle)
        if entree is None and jeton_recu in base:
            cle, entree = jeton_recu, base[jeton_recu]

        # Les trois refus, dans l'ordre ou un attaquant les rencontrerait.
        if entree is None:
            self.log_message("REFUS jeton inconnu (%s)", mac)
            return self._repondre(403, {"erreur": "jeton inconnu"})

        if entree.get("consomme_le"):
            # Le cas du rejeu : le jeton a deja servi. C'est ici qu'on
            # attrape quelqu'un qui a copie le tag d'un device enrole.
            self.log_message("REFUS rejeu de %s par %s (deja utilise par %s)",
                             cle[:6], mac, entree["device_id"])
            return self._repondre(403, {"erreur": "jeton deja utilise"})

        if time.time() > entree["expire_le"]:
            self.log_message("REFUS jeton expire (%s)", mac)
            return self._repondre(403, {"erreur": "jeton expire"})

        # Identite derivee de la MAC : stable, lisible, et le device la
        # connait deja, ce qui permet de verifier la coherence.
        propre = re.sub(r"[^0-9a-f]", "", mac.lower())
        device_id = (f"dev-{propre[-6:]}" if len(propre) >= 6
                     else f"dev-{secrets.token_hex(3)}")
        mot_de_passe = "".join(secrets.choice(ALPHABET_MDP)
                               for _ in range(LONGUEUR_MDP))

        try:
            creer_identifiants(device_id, mot_de_passe)
        except subprocess.CalledProcessError as e:
            self.log_message("ECHEC creation identifiants : %s", e)
            return self._repondre(500, {"erreur": "creation impossible"})

        entree["consomme_le"] = time.time()
        entree["device_id"] = device_id
        entree["mac"] = mac
        base[cle] = entree
        enregistrer(base)

        self.log_message("ENROLE %s (jeton %s)", device_id, cle[:6])
        return self._repondre(200, {
            "device_id": device_id,
            "password": mot_de_passe,
            "broker": "broker.ilot",
            "port": 1883,
        })

    def log_message(self, fmt, *args):
        sys.stderr.write("%s  %s\n" % (time.strftime("%H:%M:%S"), fmt % args))


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--port", type=int, default=8081)
    a = p.parse_args()

    for f in (MOSQUITTO_PASSWD, MOSQUITTO_ACL):
        f.touch(exist_ok=True)

    srv = ThreadingHTTPServer(("0.0.0.0", a.port), Enrolement)
    sys.stderr.write(f"Service d'enrolement sur le port {a.port}\n")
    srv.serve_forever()


if __name__ == "__main__":
    main()
