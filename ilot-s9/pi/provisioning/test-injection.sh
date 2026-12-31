#!/usr/bin/env bash
# Banc d'essai de injecter-panne.py, hors passerelle.
#
# Travaille sur un devices.acl fabrique dans un repertoire temporaire et
# simule le rechargement du broker. Aucun service n'est touche, donc ce
# script tourne partout, y compris sur un poste de developpement.
#
#   ./test-injection.sh
set -u

SCRIPT="$(cd "$(dirname "$0")" && pwd)/injecter-panne.py"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

ACL="$TMP/devices.acl"
OK=0
KO=0

verifier() {
    local titre="$1" attendu="$2" obtenu="$3"
    if [[ "$obtenu" == *"$attendu"* ]]; then
        printf '  ok    %s\n' "$titre"
        OK=$((OK + 1))
    else
        printf '  ECHEC %s\n' "$titre"
        printf '        attendu : %s\n' "$attendu"
        printf '        obtenu  : %s\n' "${obtenu//$'\n'/ | }"
        KO=$((KO + 1))
    fi
}

acl_trois_devices() {
    cat > "$ACL" <<'EOF'
# ACL des devices enroles
user bridge
topic read #
topic write #

user dev-aaa111
topic write tel/dev-aaa111/#
topic write evt/dev-aaa111/#
topic write st/dev-aaa111
topic read  cmd/dev-aaa111/#

user dev-bbb222
topic write tel/dev-bbb222/#
topic write evt/dev-bbb222/#
topic write st/dev-bbb222
topic read  cmd/dev-bbb222/#

user dev-ccc333
topic write tel/dev-ccc333/#
topic write evt/dev-ccc333/#
topic write st/dev-ccc333
topic read  cmd/dev-ccc333/#
EOF
}

lancer() { python3 "$SCRIPT" --fichier "$ACL" --simuler "$@" 2>&1; }

echo
echo "Banc d'essai — injecter-panne.py"
echo

# --- Etat des lieux ---------------------------------------------------------
acl_trois_devices
S=$(lancer)
verifier "etat : compte les devices museables, bridge exclu" "3 device(s) museable(s)" "$S"
verifier "etat : aucune panne au depart"       "Aucune panne en cours"   "$S"
verifier "etat : cible par defaut au milieu"   "Cible par defaut : dev-bbb222" "$S"

# --- Injection --------------------------------------------------------------
S=$(lancer --injecter --device dev-bbb222)
verifier "injection : confirme le muselage"    "dev-bbb222 : telemetrie muselee" "$S"

verifier "injection : la ligne tel/ est commentee" \
    "#topic write tel/dev-bbb222/#" "$(cat "$ACL")"

NB=$(grep -c '^topic write evt/dev-bbb222/#$' "$ACL")
verifier "injection : les evenements sont intacts" "1" "$NB"

NB=$(grep -c '^topic write st/dev-bbb222$' "$ACL")
verifier "injection : l'etat est intact"           "1" "$NB"

NB=$(grep -c '^topic read  cmd/dev-bbb222/#$' "$ACL")
verifier "injection : l'abonnement cmd est intact" "1" "$NB"

NB=$(grep -c '^topic write tel/dev-aaa111/#$' "$ACL")
verifier "injection : le voisin aaa111 est intact" "1" "$NB"

NB=$(grep -c '^topic write tel/dev-ccc333/#$' "$ACL")
verifier "injection : le voisin ccc333 est intact" "1" "$NB"

NB=$(grep -c '^topic write #$' "$ACL")
verifier "injection : le bridge est intact"        "1" "$NB"

S=$(lancer)
verifier "etat : signale la panne en cours"    "Panne en cours sur : dev-bbb222" "$S"

# --- Idempotence ------------------------------------------------------------
S=$(lancer --injecter --device dev-bbb222)
verifier "injection deux fois : ne change rien" "deja muselee" "$S"

NB=$(grep -c '^#topic write tel/dev-bbb222/#$' "$ACL")
verifier "injection deux fois : un seul diese" "1" "$NB"

# --- Reparation -------------------------------------------------------------
S=$(lancer --reparer --device dev-bbb222)
verifier "reparation : confirme"               "telemetrie retablie" "$S"

NB=$(grep -c '^topic write tel/dev-bbb222/#$' "$ACL")
verifier "reparation : la ligne est rendue"    "1" "$NB"

S=$(lancer --reparer --device dev-bbb222)
verifier "reparation deux fois : ne change rien" "deja retablie" "$S"

# --- Le fichier revient a l'identique ---------------------------------------
acl_trois_devices
AVANT=$(cat "$ACL")
lancer --injecter --device dev-ccc333 >/dev/null
lancer --reparer  --device dev-ccc333 >/dev/null
verifier "aller-retour : fichier identique a l'original" "$AVANT" "$(cat "$ACL")"

# --- Reparer tous -----------------------------------------------------------
lancer --injecter --device dev-aaa111 >/dev/null
lancer --injecter --device dev-ccc333 >/dev/null
S=$(lancer --reparer --tous)
verifier "reparer --tous : traite aaa111"      "dev-aaa111 : telemetrie retablie" "$S"
verifier "reparer --tous : traite ccc333"      "dev-ccc333 : telemetrie retablie" "$S"
S=$(lancer --reparer --tous)
verifier "reparer --tous sans panne : le dit"  "Aucune panne en cours" "$S"

# --- Cas limites ------------------------------------------------------------
S=$(lancer --injecter --device dev-inexistant)
verifier "device inconnu : refuse"             "Device inconnu" "$S"
verifier "device inconnu : liste les enroles"  "dev-aaa111"     "$S"

# Un seul device, PRECEDE du bridge : c'est le cas qui faisait tomber la
# cible par defaut sur le pont avant correction.
cat > "$ACL" <<'EOF'
user bridge
topic read #
topic write #

user dev-seul99
topic write tel/dev-seul99/#
topic write evt/dev-seul99/#
topic write st/dev-seul99
topic read  cmd/dev-seul99/#
EOF
S=$(lancer)
verifier "un seul device : previent que la panne sera visible" "ATTENTION" "$S"
verifier "un seul device : la cible n'est pas le bridge" "Cible par defaut : dev-seul99" "$S"
S=$(lancer --injecter)
verifier "un seul device : le choisit quand meme" "dev-seul99 : telemetrie muselee" "$S"

NB=$(grep -c '^topic write #$' "$ACL")
verifier "un seul device : le bridge reste intact" "1" "$NB"

printf 'user bridge\ntopic read #\n' > "$ACL"
S=$(lancer --injecter)
verifier "bridge seul : refuse au lieu de viser le pont" "rien a museler" "$S"

S=$(lancer --injecter --reparer)
verifier "--injecter et --reparer : refuse" "s'excluent" "$S"

# --- Programmation ----------------------------------------------------------
acl_trois_devices
S=$(lancer --programmer 90)
verifier "programmer : passe par systemd-run, pas par at" "systemd-run" "$S"
verifier "programmer : delai relatif"      "--on-active=90min" "$S"
verifier "programmer : lance bien --injecter" "--injecter" "$S"

S=$(lancer --programmer 45 --device dev-ccc333)
verifier "programmer : transmet la cible"  "--device dev-ccc333" "$S"

S=$(python3 "$SCRIPT" --fichier "$TMP/absent.acl" --simuler 2>&1)
verifier "ACL absente : message clair"      "introuvable" "$S"

echo
echo "  $OK verification(s) ok, $KO echec(s)"
echo
[[ $KO -eq 0 ]]
