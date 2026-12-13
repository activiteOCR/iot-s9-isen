#pragma once
/*
 * ilot_provisioning.h — Mise en service du device
 *
 * Deux etats, et un seul point d'entree qui fait passer de l'un a
 * l'autre :
 *
 *   VIERGE        aucune identite en NVS. Le device n'a ni reseau, ni
 *                 nom, ni secret. Il attend qu'on lui presente un tag.
 *
 *   PROVISIONNE   identite complete en NVS. Le device se reassocie et
 *                 se reconnecte seul a chaque demarrage, indefiniment,
 *                 sans qu'on lui represente quoi que ce soit.
 */
#include "ilot_identite.h"

/* Ne revient que lorsque le device est provisionne ET associe au reseau
 * de son ilot. Peut bloquer indefiniment : c'est l'etat normal d'un
 * objet sorti de production qu'on n'a pas encore mis en service. */
const ilot_identite_t *ilot_provisioning_assurer(void);
