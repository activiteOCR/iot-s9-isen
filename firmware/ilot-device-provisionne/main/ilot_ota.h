#pragma once

/* Lance une mise a jour depuis une URL complete. Ne revient pas en cas
 * de succes : la carte redemarre sur le nouvel emplacement. */
void ilot_ota_start(const char *url);

/* Confirme l'image courante. Tant que ce n'est pas fait, le bootloader
 * reviendra a la precedente au prochain demarrage. */
void ilot_ota_mark_valid(void);

/* Journalise localement l'emplacement, la version et l'etat de l'image.
 * A appeler des le demarrage : ne depend d'aucune connexion. */
void ilot_ota_log_state(void);

/* Publie l'etat de demarrage sur MQTT. A appeler une fois connecte. */
void ilot_ota_report_boot(void);
