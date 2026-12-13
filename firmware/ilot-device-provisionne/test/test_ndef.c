/*
 * test_ndef.c — Eprouve l'analyseur de charge utile sur machine de bureau
 *
 *   cd firmware/ilot-device/test && ./lancer.sh
 *
 * Aucun materiel, aucune chaine de compilation croisee. L'analyseur est
 * la seule piece du firmware qui manipule une entree exterieure non
 * fiable — ce qu'un telephone a ecrit dans un tag — donc la seule qui
 * merite d'etre maltraitee systematiquement.
 */
#include <stdio.h>
#include <string.h>
#include "ilot_ndef.h"

static int passes = 0, echecs = 0;

static void verifier(const char *libelle, bool condition)
{
    if (condition) {
        printf("  OK    %s\n", libelle);
        passes++;
    } else {
        printf("  ECHEC %s\n", libelle);
        echecs++;
    }
}

/* Analyse une chaine litterale, sans compter son zero terminal : on
 * reproduit ainsi une lecture de tag, ou rien ne garantit un terminateur. */
#define ANALYSER(texte, sortie) \
    ilot_ndef_analyser((texte), sizeof(texte) - 1, (sortie))

int main(void)
{
    ilot_ndef_t r;
    ilot_ndef_erreur_t e;

    printf("\n=== Cas nominal ===\n");
    e = ANALYSER("ssid=ilot-3\npsk=iot-s9-ilot-3\ntoken=46MXFZVHWFNF", &r);
    verifier("analyse acceptee",      e == ILOT_NDEF_OK);
    verifier("ssid extrait",          strcmp(r.ssid, "ilot-3") == 0);
    verifier("psk extrait",           strcmp(r.psk, "iot-s9-ilot-3") == 0);
    verifier("jeton extrait",         strcmp(r.jeton, "46MXFZVHWFNF") == 0);

    printf("\n=== Fins de ligne Windows et espaces parasites ===\n");
    e = ANALYSER("  ssid = ilot-3 \r\npsk=  secret\r\n token =XYZ \r\n", &r);
    verifier("CRLF et espaces absorbes", e == ILOT_NDEF_OK);
    verifier("ssid rogne",               strcmp(r.ssid, "ilot-3") == 0);
    verifier("psk rogne",                strcmp(r.psk, "secret") == 0);
    verifier("jeton rogne",              strcmp(r.jeton, "XYZ") == 0);

    printf("\n=== Valeur contenant un '=' ===\n");
    e = ANALYSER("ssid=ilot-3\npsk=YWJjZA==\ntoken=T", &r);
    verifier("seul le premier '=' separe", e == ILOT_NDEF_OK);
    verifier("remplissage base64 preserve", strcmp(r.psk, "YWJjZA==") == 0);

    printf("\n=== Cle inconnue, compatibilite ascendante ===\n");
    e = ANALYSER("version=2\nssid=i\npsk=p\ntoken=t\nextra=rien", &r);
    verifier("cles inconnues ignorees", e == ILOT_NDEF_OK);

    printf("\n=== Champs manquants ===\n");
    verifier("ssid absent detecte",
             ANALYSER("psk=p\ntoken=t", &r) == ILOT_NDEF_SSID_ABSENT);
    verifier("psk absent detecte",
             ANALYSER("ssid=i\ntoken=t", &r) == ILOT_NDEF_PSK_ABSENT);
    verifier("jeton absent detecte",
             ANALYSER("ssid=i\npsk=p", &r) == ILOT_NDEF_JETON_ABSENT);
    verifier("valeur vide traitee comme absente",
             ANALYSER("ssid=\npsk=p\ntoken=t", &r) == ILOT_NDEF_SSID_ABSENT);

    printf("\n=== Depassement : refus plutot que troncature ===\n");
    {
        char gros[256];
        int n = snprintf(gros, sizeof(gros), "ssid=i\npsk=");
        memset(gros + n, 'x', 100);
        n += 100;
        n += snprintf(gros + n, sizeof(gros) - n, "\ntoken=t");
        verifier("psk de 100 caracteres refuse",
                 ilot_ndef_analyser(gros, (size_t)n, &r)
                     == ILOT_NDEF_VALEUR_TROP_LONGUE);
    }

    printf("\n=== Entrees degenerees ===\n");
    verifier("tampon vide",
             ANALYSER("", &r) == ILOT_NDEF_SSID_ABSENT);
    verifier("que des sauts de ligne",
             ANALYSER("\n\n\n", &r) == ILOT_NDEF_SSID_ABSENT);
    verifier("ligne sans '='",
             ANALYSER("bonjour\nssid=i\npsk=p\ntoken=t", &r) == ILOT_NDEF_OK);
    verifier("tag non termine par un zero",
             ilot_ndef_analyser("ssid=i\npsk=p\ntoken=abc", 22, &r)
                 == ILOT_NDEF_OK);

    printf("\n=== Lecture courte : le tag contient plus que la taille donnee ===\n");
    /* Si le pilote annonce 18 octets, l'analyseur ne doit pas lire au-dela
     * et doit donc constater l'absence du jeton. */
    verifier("rien n'est lu au-dela de la taille annoncee",
             ilot_ndef_analyser("ssid=i\npsk=p\ntoken=abc", 12, &r)
                 == ILOT_NDEF_JETON_ABSENT);

    printf("\n================================\n");
    printf(" %d reussis, %d echoues\n", passes, echecs);
    printf("================================\n");
    return echecs == 0 ? 0 : 1;
}
