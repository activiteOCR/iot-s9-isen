#pragma once
/*
 * ilot_config.h — Conventions partagees de l'ilot
 *
 * La convention de topics n'est pas cosmetique : le bridge MQTT de la
 * passerelle ne remonte QUE tel/, evt/ et st/, et prefixe tout par ilotN/.
 * Publier ailleurs revient a publier dans le vide.
 */

#include <stddef.h>

#define ILOT_TOPIC_TELEMETRY "tel"   /* tel/<id>/<metrique>  montant   */
#define ILOT_TOPIC_EVENT     "evt"   /* evt/<id>/<type>      montant   */
#define ILOT_TOPIC_STATE     "st"    /* st/<id>              retenu    */
#define ILOT_TOPIC_COMMAND   "cmd"   /* cmd/<id>/<action>    descendant*/

/* Identifiant du device : CONFIG_ILOT_DEVICE_ID, ou derive de la MAC. */
const char *ilot_device_id(void);

/* Construit un topic dans un tampon fourni par l'appelant. */
void ilot_topic(char *out, size_t len, const char *prefix, const char *suffix);
