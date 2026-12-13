/*
 * ilot_ndef.c — Analyse de la charge utile de provisioning
 *
 * Volontairement sans ESP-IDF ni journalisation : l'analyseur renvoie un
 * code, l'appelant decide quoi en dire. C'est ce qui permet de le
 * compiler et de l'eprouver sur une machine de bureau (test/test_ndef.c),
 * sans carte et sans chaine de compilation croisee.
 */
#include <string.h>
#include "ilot_ndef.h"

static bool est_blanc(char c)
{
    return c == ' ' || c == '\t' || c == '\r';
}

static const char *rogner_debut(const char *d, const char *f)
{
    while (d < f && est_blanc(*d)) {
        d++;
    }
    return d;
}

static const char *rogner_fin(const char *d, const char *f)
{
    while (f > d && est_blanc(f[-1])) {
        f--;
    }
    return f;
}

/* Copie [d, f) dans dst. Echoue uniquement si la valeur ne tient pas.
 *
 * Le refus sur depassement est delibere. Tronquer une cle WPA produirait
 * un device qui ne s'associe jamais, avec pour seul symptome un code de
 * deconnexion 15 — et personne ne remonterait de la jusqu'au tag. Mieux
 * vaut refuser bruyamment le provisioning.
 *
 * Une valeur vide, elle, n'est pas une erreur de copie : le champ reste
 * vide et sera signale plus bas comme absent. "ssid absent du tag" dit
 * ou regarder ; "valeur invalide" n'apprend rien. */
static bool copier(char *dst, size_t taille, const char *d, const char *f)
{
    size_t n = (size_t)(f - d);
    if (n >= taille) {
        return false;
    }
    if (n > 0) {
        memcpy(dst, d, n);
        dst[n] = '\0';
    }
    return true;
}

ilot_ndef_erreur_t ilot_ndef_analyser(const char *texte, size_t taille,
                                      ilot_ndef_t *out)
{
    memset(out, 0, sizeof(*out));
    bool trop_long = false;

    const char *p = texte;
    const char *fin = texte + taille;

    while (p < fin) {
        const char *fin_ligne = memchr(p, '\n', (size_t)(fin - p));
        if (!fin_ligne) {
            fin_ligne = fin;          /* derniere ligne sans saut final */
        }

        const char *eq = memchr(p, '=', (size_t)(fin_ligne - p));
        if (eq) {
            /* Seul le PREMIER '=' separe : une valeur peut en contenir,
             * et le remplissage base64 d'une cle en produit souvent. */
            const char *cd = rogner_debut(p, eq);
            const char *cf = rogner_fin(cd, eq);
            const char *vd = rogner_debut(eq + 1, fin_ligne);
            const char *vf = rogner_fin(vd, fin_ligne);

            size_t lc = (size_t)(cf - cd);

            if (lc == 4 && memcmp(cd, "ssid", 4) == 0) {
                if (!copier(out->ssid, sizeof(out->ssid), vd, vf)) {
                    trop_long = true;
                }
            } else if (lc == 3 && memcmp(cd, "psk", 3) == 0) {
                if (!copier(out->psk, sizeof(out->psk), vd, vf)) {
                    trop_long = true;
                }
            } else if (lc == 5 && memcmp(cd, "token", 5) == 0) {
                if (!copier(out->jeton, sizeof(out->jeton), vd, vf)) {
                    trop_long = true;
                }
            }
            /* Toute autre cle est ignoree sans bruit : compatibilite
             * ascendante avec une application mobile plus recente. */
        }

        p = (fin_ligne < fin) ? fin_ligne + 1 : fin;
    }

    if (trop_long) {
        return ILOT_NDEF_VALEUR_TROP_LONGUE;
    }
    if (out->ssid[0] == '\0') {
        return ILOT_NDEF_SSID_ABSENT;
    }
    if (out->psk[0] == '\0') {
        return ILOT_NDEF_PSK_ABSENT;
    }
    if (out->jeton[0] == '\0') {
        return ILOT_NDEF_JETON_ABSENT;
    }
    return ILOT_NDEF_OK;
}

const char *ilot_ndef_message(ilot_ndef_erreur_t e)
{
    switch (e) {
    case ILOT_NDEF_OK:                   return "ok";
    case ILOT_NDEF_SSID_ABSENT:          return "ssid absent du tag";
    case ILOT_NDEF_PSK_ABSENT:           return "psk absent du tag";
    case ILOT_NDEF_JETON_ABSENT:         return "token absent du tag";
    case ILOT_NDEF_VALEUR_TROP_LONGUE:   return "valeur trop longue pour le device";
    }
    return "erreur inconnue";
}
