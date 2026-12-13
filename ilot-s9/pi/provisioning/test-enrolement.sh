#!/usr/bin/env bash
#
# test-enrolement.sh — Rejoue le cycle d'enrolement hors ligne
#
#   ./test-enrolement.sh
#
# Tourne n'importe ou, sans passerelle et sans root : mosquitto_passwd et
# systemctl sont simules, et tous les chemins sont rediriges vers un
# repertoire temporaire. Rien n'est touche sur la machine.
#
# A relancer apres toute modification de enroll-server.py ou de
# mint-token.py. Les quatre chemins du cycle sont couverts, plus le
# re-enrolement d'un meme device et la revocation.
#
set -uo pipefail

BAC="$(mktemp -d)"
SRC="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
mkdir -p "$BAC"/{bin,etc,var,app}

# --- Doublures ---------------------------------------------------------------
cat > "$BAC/bin/mosquitto_passwd" <<'EOF'
#!/usr/bin/env bash
case "$1" in
  -b) f="$2"; u="$3"; p="$4"
      touch "$f"; grep -v "^${u}:" "$f" > "$f.t" 2>/dev/null; mv "$f.t" "$f"
      echo "${u}:\$7\$fake\$$(echo -n "$p" | md5sum | cut -c1-20)" >> "$f" ;;
  -D) f="$2"; u="$3"
      grep -q "^${u}:" "$f" || { echo "User $u not found" >&2; exit 1; }
      grep -v "^${u}:" "$f" > "$f.t"; mv "$f.t" "$f" ;;
  *)  exit 1 ;;
esac
EOF
cat > "$BAC/bin/systemctl" <<'EOF'
#!/usr/bin/env bash
exit 0
EOF
chmod +x "$BAC/bin/"*
export PATH="$BAC/bin:$PATH"

echo "ssid=ilot-3" > "$BAC/etc/hostapd.conf"

# --- Copies instrumentees ----------------------------------------------------
for f in mint-token.py enroll-server.py; do
  sed -e "s#Path(\"/var/lib/ilot/jetons.json\")#Path(\"$BAC/var/jetons.json\")#" \
      -e "s#Path(\"/etc/mosquitto/devices.passwd\")#Path(\"$BAC/etc/devices.passwd\")#" \
      -e "s#Path(\"/etc/mosquitto/devices.acl\")#Path(\"$BAC/etc/devices.acl\")#" \
      -e "s#Path(\"/etc/hostapd/hostapd.conf\")#Path(\"$BAC/etc/hostapd.conf\")#" \
      "$SRC/$f" > "$BAC/app/$f"
  chmod +x "$BAC/app/$f"
done


python3 "$BAC/app/enroll-server.py" --port 18081 2>"$BAC/var/enroll.log" &
SRV=$!
trap 'kill $SRV 2>/dev/null' EXIT
sleep 1.5

PASSE=0; ECHEC=0
verifier() { # <libelle> <attendu> <obtenu>
  if [[ "$3" == *"$2"* ]]; then echo "  OK   $1"; PASSE=$((PASSE+1))
  else echo "  ECHEC $1"; echo "       attendu : $2"; echo "       obtenu  : $3"; ECHEC=$((ECHEC+1)); fi
}
enroler() { curl -s -X POST "http://127.0.0.1:18081/enroll" \
    -H 'Content-Type: application/json' -d "{\"token\":\"$1\",\"mac\":\"$2\"}"; }

echo
echo "=== 1. Frappe ==="
SORTIE=$(python3 "$BAC/app/mint-token.py" -n 1 -m 60)
echo "$SORTIE"
JETON=$(echo "$SORTIE" | sed -n '4p' | tr -d ' ')
verifier "jeton de 12 caracteres"      "$(echo -n "$JETON" | wc -c)" "12"
verifier "alphabet sans 0 O 1 I L U"   "" "$(echo "$JETON" | grep -c '[0O1ILU]' | sed 's/^1$/TROUVE/;s/^0$//')"
verifier "SSID lu depuis hostapd.conf" "ssid=ilot-3" "$SORTIE"

echo
echo "=== 2. Enrolement nominal, jeton recopie en minuscules avec espaces ==="
SALE="$(echo "$JETON" | tr 'A-Z' 'a-z' | sed 's/\(....\)\(....\)\(....\)/\1 \2 \3/')"
echo "  jeton saisi : '$SALE'"
R=$(enroler "$SALE" "AA:BB:CC:03:8D:3C"); echo "  -> $R"
verifier "identite derivee de la MAC"  '"device_id": "dev-038d3c"' "$R"
verifier "mot de passe alphanumerique" "" "$(python3 - "$R" <<'PY'
import json,sys,re
p=json.loads(sys.argv[1])["password"]
print("" if re.fullmatch(r"[A-Za-z0-9]{24}",p) else "NON-ALPHANUM:"+p)
PY
)"
verifier "reponse terminee par un saut de ligne" "OUI" \
  "$(curl -s -o /dev/null -w '' -X POST http://127.0.0.1:18081/enroll -d '{"token":"x"}' >/dev/null; \
     curl -s -X POST http://127.0.0.1:18081/enroll -H 'Content-Type: application/json' \
       -d '{"token":"ZZZZZZZZZZZZ","mac":"a"}' | od -c | grep -q '\\n' && echo OUI)"

echo
echo "=== 3. Les trois refus ==="
verifier "rejeu"         '"jeton deja utilise"' "$(enroler "$JETON" 'AA:BB:CC:99:99:99')"
verifier "jeton inconnu" '"jeton inconnu"'      "$(enroler 'ZZZZZZZZZZZZ' 'AA:BB:CC:11:11:11')"
COURT=$(python3 "$BAC/app/mint-token.py" -n 1 -m 0 | sed -n '4p' | tr -d ' ')
sleep 1
verifier "jeton expire"  '"jeton expire"'       "$(enroler "$COURT" 'AA:BB:CC:22:22:22')"

echo
echo "=== 4. Re-enrolement du meme device (carte reflashee en seance) ==="
J2=$(python3 "$BAC/app/mint-token.py" -n 1 -m 60 | sed -n '4p' | tr -d ' ')
R2=$(enroler "$J2" "AA:BB:CC:03:8D:3C"); echo "  -> $R2"
N=$(grep -c "^user dev-038d3c$" "$BAC/etc/devices.acl")
verifier "une seule strophe ACL, pas deux" "1" "$N"
N=$(grep -c "^dev-038d3c:" "$BAC/etc/devices.passwd")
verifier "une seule ligne de mot de passe" "1" "$N"

echo
echo "=== 5. Revocation ==="
python3 "$BAC/app/mint-token.py" --revoquer dev-038d3c
verifier "mot de passe retire" "0" "$(grep -c '^dev-038d3c:' "$BAC/etc/devices.passwd")"
verifier "strophe ACL retiree" "0" "$(grep -c '^user dev-038d3c$' "$BAC/etc/devices.acl")"

echo
echo "=== 6. Etat final ==="
python3 "$BAC/app/mint-token.py" --liste
echo "--- devices.acl ---"; cat "$BAC/etc/devices.acl"
echo "--- journal du service ---"; cat "$BAC/var/enroll.log"

echo
echo "================================"
echo " $PASSE reussis, $ECHEC echoues"
echo "================================"
[[ $ECHEC -eq 0 ]]
