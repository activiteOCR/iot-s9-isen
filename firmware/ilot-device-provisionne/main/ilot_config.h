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

/* Identifiant du device, implemente dans ilot_identite.c.
 *
 * Une fois provisionne : celui que le service d'enrolement lui a
 * attribue. Avant : un identifiant provisoire derive de la MAC, qui ne
 * sert qu'aux journaux — mais qui coincide avec celui qu'il recevra,
 * ce qui permet de suivre un device dans les traces avant meme qu'il
 * ait une identite. */
const char *ilot_device_id(void);

/* Construit un topic dans un tampon fourni par l'appelant. */
void ilot_topic(char *out, size_t len, const char *prefix, const char *suffix);
