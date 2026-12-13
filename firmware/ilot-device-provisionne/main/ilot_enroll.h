#pragma once
/*
 * ilot_enroll.h — Client du service d'enrolement de la passerelle
 *
 * Echange un jeton a usage unique contre une identite MQTT propre au
 * device. Cote passerelle, c'est enroll-server.py qui repond.
 */
#include <stdbool.h>
#include "ilot_identite.h"

typedef enum {
    ILOT_ENROLL_OK = 0,
    ILOT_ENROLL_JETON_INCONNU,      /* 403 — jeton jamais frappe        */
    ILOT_ENROLL_JETON_CONSOMME,     /* 403 — deja utilise par un autre  */
    ILOT_ENROLL_JETON_EXPIRE,       /* 403 — hors de sa fenetre         */
    ILOT_ENROLL_REFUS,              /* 403 — motif non reconnu          */
    ILOT_ENROLL_INJOIGNABLE,        /* service absent ou reseau coupe   */
    ILOT_ENROLL_REPONSE_INVALIDE,   /* 200 mais contenu inexploitable   */
} ilot_enroll_erreur_t;

/* Presente le jeton au service et remplit l'identite en cas de succes.
 * ssid et psk ne viennent pas du service : ils sont recopies depuis le
 * tag, pour que l'identite enregistree soit complete et que le device
 * sache se reconnecter seul au prochain demarrage. */
ilot_enroll_erreur_t ilot_enroll_demander(const char *jeton,
                                          const char *ssid,
                                          const char *psk,
                                          ilot_identite_t *out);

const char *ilot_enroll_message(ilot_enroll_erreur_t e);
