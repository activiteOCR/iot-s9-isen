#pragma once
/*
 * ilot_tag.h — Source de la charge utile de provisioning
 *
 * Une seule interface, deux implementations possibles, choisies dans
 * menuconfig :
 *
 *   - la console, aujourd'hui : on tape `provision <ssid> <psk> <jeton>`
 *     et le firmware se comporte comme si un tag venait d'etre ecrit
 *   - le ST25DV, quand les cartes seront la : la broche GPO signale
 *     qu'un lecteur a ecrit, le firmware relit la memoire en I2C
 *
 * La frontiere est placee ici exprès. Tout ce qui est en aval — analyse,
 * enrolement, stockage, machine a etats — ne sait pas d'ou vient la
 * charge utile et n'aura pas une ligne a changer le jour de la bascule.
 * C'est aussi ce qui permet de developper et d'eprouver la totalite du
 * chantier 2 sans attendre le materiel.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* 256 octets : largement au-dessus des trois lignes attendues, largement
 * en-dessous des 4 Ko du plus petit ST25DV. */
#define ILOT_TAILLE_CHARGE 256

typedef struct {
    char   octets[ILOT_TAILLE_CHARGE];
    size_t taille;
} ilot_charge_t;

/* Met la source en service. A appeler une fois au demarrage, qu'on soit
 * provisionne ou non : la console sert aussi a effacer l'identite. */
void ilot_tag_demarrer(void);

/* Attend qu'une charge utile soit presentee.
 * timeout_ms a 0 signifie "indefiniment". */
bool ilot_tag_attendre(ilot_charge_t *out, uint32_t timeout_ms);
