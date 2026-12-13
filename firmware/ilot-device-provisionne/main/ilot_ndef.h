#pragma once
/*
 * ilot_ndef.h — Analyse de la charge utile de provisioning
 *
 * Le tag porte un enregistrement NDEF de type texte, dont le contenu est
 * une suite de paires cle=valeur, une par ligne :
 *
 *     ssid=ilot-3
 *     psk=iot-s9-ilot-3
 *     token=46MXFZVHWFNF
 *
 * ATTENTION a ce que cette fonction recoit. Un enregistrement NDEF texte
 * commence par un octet d'etat et un code de langue ("\x02en") avant le
 * texte proprement dit. C'est au pilote du tag de les retirer : ce module
 * ne voit que le texte. Garder cette frontiere nette evite d'avoir a
 * reecrire l'analyseur le jour ou la source change.
 *
 * Aucune dependance a ESP-IDF : ce fichier compile et se teste sur une
 * machine de bureau. C'est la piece la plus exposee aux erreurs d'analyse,
 * donc celle qu'il faut pouvoir eprouver sans materiel.
 */
#include <stddef.h>
#include "ilot_identite.h"

#define ILOT_TAILLE_JETON 40

typedef struct {
    char ssid[ILOT_TAILLE_SSID];
    char psk[ILOT_TAILLE_PSK];
    char jeton[ILOT_TAILLE_JETON];
} ilot_ndef_t;

typedef enum {
    ILOT_NDEF_OK = 0,
    ILOT_NDEF_SSID_ABSENT,
    ILOT_NDEF_PSK_ABSENT,
    ILOT_NDEF_JETON_ABSENT,
    ILOT_NDEF_VALEUR_TROP_LONGUE,
} ilot_ndef_erreur_t;

/* Extrait ssid, psk et token du texte fourni.
 *
 * `texte` n'a pas besoin d'etre termine par un zero : seule `taille`
 * fait foi. La memoire d'un tag est rarement propre, et se fier a un
 * terminateur qui n'existe pas est le defaut classique de ce genre de
 * code.
 *
 * Les cles inconnues sont ignorees sans erreur : un tag ecrit par une
 * version ulterieure de l'application mobile doit rester exploitable.
 *
 * Le jeton est transmis tel qu'il a ete lu. C'est le service
 * d'enrolement qui le normalise — la casse et les separateurs sont son
 * affaire, pas celle du device.
 */
ilot_ndef_erreur_t ilot_ndef_analyser(const char *texte, size_t taille,
                                      ilot_ndef_t *out);

/* Message lisible correspondant a un code d'erreur. */
const char *ilot_ndef_message(ilot_ndef_erreur_t e);
