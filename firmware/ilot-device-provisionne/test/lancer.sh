#!/usr/bin/env bash
#
# lancer.sh — Compile et execute les tests hors cible
#
#   cd firmware/ilot-device/test && ./lancer.sh
#
# Rien d'ESP-IDF ici : juste gcc. Les modules testes sont ceux qui ne
# dependent d'aucun peripherique, a commencer par l'analyseur de charge
# utile de provisioning — la seule partie du firmware qui traite une
# entree exterieure non fiable.
#
# Les desinfecteurs sont actifs : une lecture hors bornes sur un tampon
# venu d'un tag doit faire echouer le test, pas se manifester six
# semaines plus tard par un redemarrage inexplique en seance.
#
set -euo pipefail

ICI="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
MAIN="$ICI/../main"
BIN="$(mktemp -d)/test_ndef"

gcc -std=c11 -Wall -Wextra -Werror -O1 \
    -fsanitize=address,undefined \
    -I"$MAIN" \
    "$MAIN/ilot_ndef.c" "$ICI/test_ndef.c" \
    -o "$BIN"

"$BIN"
