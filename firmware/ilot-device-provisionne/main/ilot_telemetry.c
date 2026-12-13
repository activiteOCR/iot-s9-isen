/*
 * ilot_telemetry.c — Telemetrie periodique
 *
 * La telemetrie est SYNTHETIQUE, et c'est un choix pedagogique assume.
 * Un capteur reel donnerait des valeurs que personne ne peut faire varier
 * a la demande ; ici l'enseignant peut provoquer une derive, un plateau ou
 * une panne franche au moment ou il veut que la supervision reagisse.
 *
 * Les deux grandeurs reelles — RSSI et temps de fonctionnement — suffisent
 * a diagnostiquer la majorite des incidents radio du module 5.
 */
#include <stdio.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "ilot_config.h"
#include "ilot_mqtt.h"
#include "ilot_wifi.h"
#include "ilot_telemetry.h"

static const char *TAG = "tel";

/* Marche aleatoire bornee autour d'une valeur de repos : produit une
 * courbe qui ressemble a une mesure physique, sans capteur. */
static float derive(float valeur, float repos, float pas, float min, float max)
{
    float bruit = ((float)(esp_random() % 2000) / 1000.0f - 1.0f) * pas;
    valeur += bruit + (repos - valeur) * 0.05f;
    if (valeur < min) valeur = min;
    if (valeur > max) valeur = max;
    return valeur;
}

static void telemetry_task(void *arg)
{
    float temperature = 21.0f;
    float humidite    = 48.0f;
    char payload[64];

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(CONFIG_ILOT_TELEMETRY_PERIOD_S * 1000));

        if (!ilot_mqtt_is_connected()) {
            continue;
        }

        temperature = derive(temperature, 21.0f, 0.4f, 15.0f, 32.0f);
        humidite    = derive(humidite,    48.0f, 1.5f, 25.0f, 80.0f);

        /* Objet JSON plat : c'est ce que Telegraf attend sur tel/.
         * Une valeur brute comme "21.4" serait ignoree en silence. */
        snprintf(payload, sizeof(payload), "{\"value\":%.2f}", temperature);
        ilot_mqtt_publish(ILOT_TOPIC_TELEMETRY, "temperature", payload, 0, false);

        snprintf(payload, sizeof(payload), "{\"value\":%.1f}", humidite);
        ilot_mqtt_publish(ILOT_TOPIC_TELEMETRY, "humidite", payload, 0, false);

        /* Metriques reelles : les seules qui servent au diagnostic. */
        snprintf(payload, sizeof(payload), "{\"value\":%d}", ilot_wifi_rssi());
        ilot_mqtt_publish(ILOT_TOPIC_TELEMETRY, "rssi", payload, 0, false);

        int64_t uptime = esp_timer_get_time() / 1000000;
        snprintf(payload, sizeof(payload), "{\"value\":%lld}", uptime);
        ilot_mqtt_publish(ILOT_TOPIC_TELEMETRY, "uptime", payload, 0, false);

        ESP_LOGD(TAG, "%.2f degC, %.1f %%, %d dBm, %lld s",
                 temperature, humidite, ilot_wifi_rssi(), uptime);
    }
}

void ilot_telemetry_start(void)
{
    xTaskCreate(telemetry_task, "telemetry", 4096, NULL, 4, NULL);
    ESP_LOGI(TAG, "telemetrie toutes les %d s", CONFIG_ILOT_TELEMETRY_PERIOD_S);
}
