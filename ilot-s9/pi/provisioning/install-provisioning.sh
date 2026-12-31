#!/usr/bin/env bash
#
# install-provisioning.sh — Installe le service d'enrolement sur la passerelle
#
#   sudo ./install-provisioning.sh <numero_ilot>
#   sudo ./install-provisioning.sh <numero_ilot> --forcer
#
# Ce script fait basculer mosquitto de l'anonymat a l'authentification.
# C'est le passage du chantier 1 au chantier 2 : jusqu'ici n'importe qui
# sur le reseau de l'ilot pouvait publier n'importe quoi, sous n'importe
# quelle identite.
#
# DEUX MODES. Le script detecte une installation existante et bascule en
# mise a jour : il remplace les scripts et laisse les comptes, l'ACL et
# le mot de passe du bridge intacts.
#
# Sans cette distinction, un second passage reecrirait devices.acl depuis
# zero : les devices deja enroles garderaient leur mot de passe mais
# perdraient leurs regles. Ils continueraient a se connecter, et toutes
# leurs publications seraient refusees — en silence, puisque MQTT ne
# signale rien au publieur. Une panne indiagnosticable creee par
# l'outil cense la prevenir.
#
# --forcer repart de zero : nouveaux mots de passe bridge et admin,
# nouvelle ACL. Tous les devices enroles devront l'etre a nouveau.
#
set -euo pipefail

ILOT="${1:-}"
FORCER="${2:-}"

if ! [[ "$ILOT" =~ ^[1-5]$ ]]; then
    echo "Usage : sudo $0 <numero_ilot> [--forcer]   (ilot 1 a 5)" >&2
    exit 1
fi
if [[ $EUID -ne 0 ]]; then
    echo "Ce script doit etre lance avec sudo." >&2
    exit 1
fi

CONF_ILOT=/etc/mosquitto/conf.d/ilot.conf
IP_LAPTOP="10.10.${ILOT}.2"

# --- Choix du mode -----------------------------------------------------------
MODE=installation
if [[ -f /etc/systemd/system/ilot-enroll.service ]] \
   && grep -q "^allow_anonymous false" "$CONF_ILOT" 2>/dev/null; then
    MODE=mise-a-jour
fi
if [[ "$FORCER" == "--forcer" ]]; then
    MODE=installation
fi

if [[ "$MODE" == "mise-a-jour" ]]; then
    echo "Installation existante detectee -> MISE A JOUR des scripts seuls."
    echo "Comptes, ACL et mot de passe du bridge conserves."
    echo "(sudo $0 $ILOT --forcer pour tout reinitialiser)"
    echo
fi

# --- Scripts et unite systemd (dans les deux modes) --------------------------
echo "[1/4] Installation des scripts"
install -m 755 enroll-server.py /usr/local/bin/enroll-server
install -m 755 mint-token.py    /usr/local/bin/mint-token

# Outil enseignant du chantier 5. Mode 750 et non 755 : les etudiants ont
# un compte sur la passerelle, et un script nomme « injecter-panne »
# repond a lui seul a la question qu'on leur pose ce jour-la.
if [[ -f injecter-panne.py ]]; then
    install -m 750 -o root -g root injecter-panne.py /usr/local/sbin/injecter-panne
fi
mkdir -p /var/lib/ilot

cat > /etc/systemd/system/ilot-enroll.service <<EOF
[Unit]
Description=Service d'enrolement des devices de l'ilot
After=mosquitto.service
Wants=mosquitto.service

[Service]
Type=simple
ExecStart=/usr/local/bin/enroll-server --port 8081
Restart=on-failure
RestartSec=5

[Install]
WantedBy=multi-user.target
EOF

# --- Comptes et ACL (installation initiale seulement) ------------------------
if [[ "$MODE" == "installation" ]]; then
    MDP_BRIDGE="$(head -c 18 /dev/urandom | base64 | tr -dc 'A-Za-z0-9')"
    MDP_ADMIN="$(head -c 12 /dev/urandom | base64 | tr -dc 'A-Za-z0-9')"

    echo "[2/4] Comptes MQTT"
    touch /etc/mosquitto/devices.passwd
    chmod 600 /etc/mosquitto/devices.passwd

    # Le bridge vers le laptop a besoin de son propre compte : avec
    # allow_anonymous a false, il ne passerait plus.
    mosquitto_passwd -b /etc/mosquitto/devices.passwd bridge "${MDP_BRIDGE}"

    # Compte d'administration : sans lui, vos propres mosquitto_sub de
    # controle seraient refuses et vous seriez aveugle sur votre passerelle.
    mosquitto_passwd -b /etc/mosquitto/devices.passwd admin "${MDP_ADMIN}"

    cat > /etc/mosquitto/devices.acl <<'EOF'
# ---------------------------------------------------------------------------
# Controle d'acces par device
#
# Chaque device n'ecrit que sous SON identifiant et ne lit que SES
# commandes. Les regles sont ajoutees par le service d'enrolement a
# mesure que les devices sont mis en service.
#
# Sans ces regles, un device compromis pourrait publier de la fausse
# telemetrie au nom de n'importe quel autre, ou intercepter leurs
# commandes de mise a jour.
# ---------------------------------------------------------------------------

# Le bridge remonte tout vers le laptop : il lui faut un acces global.
user bridge
topic readwrite #

# Compte d'observation de l'enseignant.
user admin
topic readwrite #
EOF
    chmod 600 /etc/mosquitto/devices.acl
    chown mosquitto:mosquitto /etc/mosquitto/devices.passwd /etc/mosquitto/devices.acl
else
    echo "[2/4] Comptes MQTT — inchanges"
    MDP_BRIDGE=""
    MDP_ADMIN=""
fi

# --- Configuration de mosquitto ----------------------------------------------
echo "[3/4] Configuration de mosquitto"
python3 - "$ILOT" "$MDP_BRIDGE" "$MODE" <<'PYEOF'
import re, sys, pathlib
ilot, mdp, mode = sys.argv[1], sys.argv[2], sys.argv[3]
p = pathlib.Path("/etc/mosquitto/conf.d/ilot.conf")
t = p.read_text()
avant = t

if mode == "installation":
    t = t.replace(
        "# TP2 remplacera ceci par une authentification par certificat client.\nallow_anonymous true",
        "# Chantier 2 : plus d'anonymat. Chaque device a son compte, cree par\n"
        "# le service d'enrolement, et une ACL limitee a ses propres topics.\n"
        "allow_anonymous false\n"
        "password_file /etc/mosquitto/devices.passwd\n"
        "acl_file /etc/mosquitto/devices.acl")

    if "allow_anonymous false" not in t:
        t = re.sub(r"^allow_anonymous true\s*$",
                   "allow_anonymous false\n"
                   "password_file /etc/mosquitto/devices.passwd\n"
                   "acl_file /etc/mosquitto/devices.acl",
                   t, count=1, flags=re.M)

    # Identifiants du bridge, juste apres son adresse.
    if "remote_username" not in t:
        t = t.replace(f"remote_clientid ilot{ilot}",
                      f"remote_clientid ilot{ilot}\n"
                      f"remote_username bridge\n"
                      f"remote_password {mdp}")
    else:
        # Reinstallation : le mot de passe du bridge vient de changer, il
        # faut le reporter, sans quoi le pont ne se reconnecterait plus.
        t = re.sub(r"^remote_password .*$", f"remote_password {mdp}",
                   t, count=1, flags=re.M)

# Pose dans les deux modes. Sans cette ligne, l'etape 4 du chantier est
# indemontrable : mosquitto ne trace les refus d'ACL qu'au niveau debug,
# et la configuration Debian s'arrete a `information`. Un message rejete
# par une ACL disparait alors integralement — MQTT ne previent pas le
# publieur, et le broker n'en garde aucune trace. L'etudiant cherche une
# panne reseau pendant une heure. Nous en avons fait l'experience.
if "log_type" not in t:
    t += ("\n# Les refus d'ACL ne sont traces qu'au niveau debug. Sans cela, un\n"
          "# message rejete n'apparait NULLE PART : ni cote client, ni dans le\n"
          "# journal. Verbeux, mais c'est le prix d'un systeme diagnosticable.\n"
          "log_type all\n")

if t != avant:
    p.write_text(t)
    print("    ilot.conf mis a jour")
else:
    print("    ilot.conf deja conforme")
PYEOF

if timeout 3 mosquitto -c /etc/mosquitto/mosquitto.conf -v 2>&1 | grep -q "Error"; then
    echo >&2
    echo "ERREUR : configuration mosquitto invalide." >&2
    timeout 3 mosquitto -c /etc/mosquitto/mosquitto.conf -v 2>&1 | grep -i error >&2
    exit 1
fi

# --- Demarrage ---------------------------------------------------------------
echo "[4/4] Demarrage"
systemctl daemon-reload
systemctl restart mosquitto
systemctl enable ilot-enroll >/dev/null 2>&1
systemctl restart ilot-enroll
sleep 2

systemctl is-active --quiet ilot-enroll || {
    echo "ERREUR : le service d'enrolement n'a pas demarre." >&2
    echo "sudo journalctl -u ilot-enroll -n 20" >&2
    exit 1
}

echo
echo "=============================================="
if [[ "$MODE" == "mise-a-jour" ]]; then
    echo " Scripts mis a jour sur l'ilot ${ILOT}"
else
    echo " Enrolement actif sur l'ilot ${ILOT}"
fi
echo
echo "   Service   ->  http://192.168.$((10 * ILOT)).1:8081/enroll"
echo "   Jetons    ->  sudo mint-token -n 4"
echo "   Etat      ->  sudo mint-token --liste"
echo "   Revoquer  ->  sudo mint-token --revoquer dev-xxxxxx"
echo
echo " Journaux, et ils ne sont pas au meme endroit :"
echo "   Broker       ->  sudo tail -f /var/log/mosquitto/mosquitto.log"
echo "   Enrolement   ->  sudo journalctl -u ilot-enroll -f"
echo
echo " Le broker n'ecrit PAS dans journalctl : la configuration Debian le"
echo " redirige vers un fichier. Chercher un refus d'ACL avec journalctl"
echo " ne donne rien, et laisse croire qu'il n'y a pas eu de refus."
echo

if [[ "$MODE" == "installation" ]]; then
    echo " Admin     ->  mosquitto_sub -h 192.168.$((10 * ILOT)).1 -u admin -P ${MDP_ADMIN} -t '#' -v"
    echo
    echo " Mot de passe admin : ${MDP_ADMIN}"
    echo " Notez-le : il n'est affiche qu'une fois."
    echo
    echo " Le bridge vers ${IP_LAPTOP} a desormais son propre compte."
    echo " Les devices anonymes du chantier 1 ne se connectent PLUS :"
    echo " c'est voulu, ils doivent etre enroles."
else
    echo " Comptes, ACL et devices enroles : inchanges."
    echo " Mot de passe admin : inchange (non recuperable, il est hache)."
    echo " Pour en definir un nouveau :"
    echo "   sudo mosquitto_passwd -b /etc/mosquitto/devices.passwd admin <nouveau>"
    echo "   sudo systemctl reload mosquitto"
fi
echo "=============================================="
