#pragma once
#include <stdbool.h>

/* Demarre le Wi-Fi en station et bloque jusqu'a l'obtention d'une IP. */
void ilot_wifi_start(void);

/* Vrai entre l'obtention d'une adresse et la deconnexion. */
bool ilot_wifi_is_connected(void);

/* Dernier RSSI mesure, en dBm. 0 si indisponible. */
int ilot_wifi_rssi(void);
