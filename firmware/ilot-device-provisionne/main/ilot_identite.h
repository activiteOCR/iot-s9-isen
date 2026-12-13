#pragma once
/*
 * ilot_identite.h — Identite persistante du device
 *
 * Tout ce qui distingue CE device des autres vit ici, en NVS, et nulle
 * part dans le binaire. C'est le basculement du chantier 2 : le firmware
 * devient identique sur toute la flotte, et publiable sans risque.
 */
#include <stdbool.h>

#define ILOT_TAILLE_ID      24
#define ILOT_TAILLE_MDP     40
#define ILOT_TAILLE_URI     80
#define ILOT_TAILLE_SSID    33
#define ILOT_TAILLE_PSK     65

typedef struct {
    char device_id[ILOT_TAILLE_ID];
    char mot_de_passe[ILOT_TAILLE_MDP];
    char broker_uri[ILOT_TAILLE_URI];
    char ssid[ILOT_TAILLE_SSID];
    char psk[ILOT_TAILLE_PSK];
} ilot_identite_t;

/* Relit l'identite depuis la NVS.
 * true si le device est provisionne, false s'il ne l'est pas encore. */
bool ilot_identite_charger(ilot_identite_t *out);

/* Ecrit l'identite en NVS. Les cinq champs sont ecrits puis valides en
 * une seule transaction : un device a demi provisionne serait pire
 * qu'un device vierge, parce qu'il aurait l'air configure. */
bool ilot_identite_enregistrer(const ilot_identite_t *id);

/* Efface l'identite. Le device redevient vierge et attendra un nouveau
 * geste de provisioning au prochain demarrage. */
void ilot_identite_effacer(void);

/* L'identite courante, ou NULL tant que le device n'est pas provisionne. */
const ilot_identite_t *ilot_identite(void);

/* Adresse MAC de la station Wi-Fi, en "aa:bb:cc:dd:ee:ff".
 * C'est ce que le device presente au service d'enrolement, et ce dont
 * celui-ci derive l'identifiant. */
const char *ilot_mac(void);
