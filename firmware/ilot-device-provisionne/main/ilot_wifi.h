#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Initialise la pile Wi-Fi en station, sans se connecter a quoi que ce
 * soit. A appeler une seule fois, avant tout le reste : au demarrage le
 * device ne sait pas encore sur quel reseau il ira. */
void ilot_wifi_init(void);

/* Associe le device au reseau indique et attend une adresse IP.
 *
 * Peut etre appelee plusieurs fois, avec des reseaux differents : c'est
 * ce qui permet de reprovisionner un device vers un autre ilot sans le
 * redemarrer. Renvoie false si rien n'aboutit dans le delai imparti. */
bool ilot_wifi_connecter(const char *ssid, const char *psk,
                         uint32_t timeout_ms);

/* Vrai entre l'obtention d'une adresse et la deconnexion. */
bool ilot_wifi_is_connected(void);

/* Dernier RSSI mesure, en dBm. 0 si indisponible. */
int ilot_wifi_rssi(void);
