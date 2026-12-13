/*
 * main.c — Firmware de reference de l'ilot
 *
 * Sequence de demarrage, et l'ordre compte :
 *
 *   NVS -> Wi-Fi -> MQTT -> telemetrie -> confirmation de l'image
 *
 * La confirmation arrive EN DERNIER, et seulement apres une periode de
 * fonctionnement nominal. Une image qui demarre mais n'arrive pas a se
 * connecter n'atteindra jamais cette ligne : au prochain redemarrage, le
 * bootloader reviendra de lui-meme a la version precedente.
 *
 * Confirmer des les premieres lignes de app_main() reviendrait a valider
 * n'importe quelle image capable de demarrer, y compris une qui ne sert
 * plus a rien. C'est l'erreur classique, et elle vide le schema A/B de
 * son interet.
 */
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "ilot_config.h"
#include "ilot_wifi.h"
#include "ilot_mqtt.h"
#include "ilot_ota.h"
#include "ilot_telemetry.h"

static const char *TAG = "main";

/* Critere de validation d'une image fraichement installee.
 *
 * ATTENTION a la facon de le mesurer. Un instantane unique — "au bout de
 * 60 s, est-ce que ca marche ?" — produit des faux positifs : un broker
 * lent a repondre, une resolution DNS qui traine, et une image saine se
 * fait refuser, donc annuler au redemarrage suivant.
 * Constate en vrai sur cette plateforme : 141 s pour atteindre le broker
 * apres un incident DNS sur la passerelle.
 *
 * On observe donc en continu jusqu'a une echeance, et on confirme des que
 * le fonctionnement est nominal depuis assez longtemps. L'echeance ne sert
 * qu'a trancher le cas ou ca ne revient jamais.
 *
 * En production, le critere est souvent fonctionnel plutot que temporel :
 * "le device a remonte dix mesures acceptees par le backend". */
#define VALIDATION_ECHEANCE_MS  300000   /* au-dela, on renonce       */
#define VALIDATION_STABLE_MS     30000   /* duree nominale exigee     */
#define VALIDATION_PAS_MS         5000   /* periode d'echantillonnage */

/* Attend un fonctionnement nominal continu de VALIDATION_STABLE_MS, sans
 * depasser VALIDATION_ECHEANCE_MS. Renvoie true si le critere est atteint. */
static bool attendre_fonctionnement_nominal(void)
{
    int ecoule = 0;
    int stable = 0;

    while (ecoule < VALIDATION_ECHEANCE_MS) {
        vTaskDelay(pdMS_TO_TICKS(VALIDATION_PAS_MS));
        ecoule += VALIDATION_PAS_MS;

        if (ilot_wifi_is_connected() && ilot_mqtt_is_connected()) {
            stable += VALIDATION_PAS_MS;
            if (stable >= VALIDATION_STABLE_MS) {
                return true;
            }
        } else {
            /* Toute coupure remet le compteur a zero : on exige une
             * periode nominale CONTINUE, pas un cumul. */
            if (stable > 0) {
                ESP_LOGW(TAG, "interruption a %d s — compteur remis a zero",
                         ecoule / 1000);
            }
            stable = 0;
        }
    }
    return false;
}

void app_main(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES ||
        err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    ESP_LOGI(TAG, "=== ilot %d / device %s ===",
             CONFIG_ILOT_NUMERO, ilot_device_id());

    /* Avant toute connexion : on veut cette information meme — surtout —
     * quand le reseau ne fonctionne pas. */
    ilot_ota_log_state();

    ilot_wifi_start();          /* bloque jusqu'a l'obtention d'une IP */
    ilot_mqtt_start();
    ilot_telemetry_start();

    /* Observation continue, puis confirmation. */
    ESP_LOGI(TAG, "validation si fonctionnement nominal pendant %d s "
                  "(echeance %d s)",
             VALIDATION_STABLE_MS / 1000, VALIDATION_ECHEANCE_MS / 1000);

    if (attendre_fonctionnement_nominal()) {
        ilot_ota_mark_valid();
    } else {
        ESP_LOGE(TAG, "fonctionnement degrade — image NON confirmee, "
                      "retour arriere au prochain redemarrage");
    }

    vTaskDelete(NULL);
}
