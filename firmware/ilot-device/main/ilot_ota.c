/*
 * ilot_ota.c — Mise a jour A/B et retour arriere
 *
 * Le mecanisme complet :
 *   1. l'image tourne depuis ota_0 (ou ota_1)
 *   2. esp_https_ota ecrit la nouvelle image dans l'AUTRE emplacement
 *   3. otadata pointe vers le nouvel emplacement, la carte redemarre
 *   4. la nouvelle image demarre en etat PENDING_VERIFY
 *   5. elle doit se declarer valide, sinon le bootloader revient en arriere
 *
 * L'etape 5 est celle qui compte. Une image qui demarre mais n'arrive pas
 * a se connecter ne se declarera jamais valide, et la carte reviendra
 * d'elle-meme a la version precedente. C'est tout l'interet du schema A/B
 * par rapport a un simple reflash.
 */
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_https_ota.h"
#include "esp_http_client.h"
#include "esp_app_desc.h"
#include "ilot_config.h"
#include "ilot_mqtt.h"
#include "ilot_ota.h"

static const char *TAG = "ota";

static void publish_event(const char *type, const char *fmt, ...)
{
    char payload[192];
    va_list args;
    va_start(args, fmt);
    vsnprintf(payload, sizeof(payload), fmt, args);
    va_end(args);
    ilot_mqtt_publish(ILOT_TOPIC_EVENT, type, payload, 1, false);
}

static const char *running_version(void)
{
    const esp_app_desc_t *desc = esp_app_get_description();
    return desc ? desc->version : "inconnue";
}

/* Libelle de l'etat de l'image courante. */
static const char *etat_image(void)
{
    const esp_partition_t *running = esp_ota_get_running_partition();
    esp_ota_img_states_t state;

    if (esp_ota_get_state_partition(running, &state) != ESP_OK) {
        return "inconnu";
    }
    switch (state) {
    case ESP_OTA_IMG_VALID:          return "valide";
    case ESP_OTA_IMG_PENDING_VERIFY: return "en_verification";
    case ESP_OTA_IMG_NEW:            return "neuve";
    case ESP_OTA_IMG_ABORTED:        return "abandonnee";
    default:                         return "indefini";
    }
}

/* Journalisation LOCALE, appelee au demarrage avant toute connexion.
 *
 * Separee de la publication a dessein : quand une image est defaillante,
 * MQTT ne se connecte jamais, et c'est precisement le moment ou l'on a
 * besoin de savoir sur quel emplacement on tourne et dans quel etat.
 * Faire dependre cette information du reseau, c'est la perdre quand elle
 * compte le plus. */
void ilot_ota_log_state(void)
{
    const esp_partition_t *running = esp_ota_get_running_partition();
    ESP_LOGI(TAG, "demarrage sur %s, version %s, etat %s",
             running->label, running_version(), etat_image());
}

/* Publication, appelee a la connexion au broker. */
void ilot_ota_report_boot(void)
{
    const esp_partition_t *running = esp_ota_get_running_partition();
    publish_event("boot",
        "{\"version\":\"%s\",\"partition\":\"%s\",\"etat\":\"%s\"}",
        running_version(), running->label, etat_image());
}

void ilot_ota_mark_valid(void)
{
    const esp_partition_t *running = esp_ota_get_running_partition();
    esp_ota_img_states_t state;

    if (esp_ota_get_state_partition(running, &state) != ESP_OK) {
        return;
    }
    if (state != ESP_OTA_IMG_PENDING_VERIFY) {
        return;   /* deja validee, ou premiere image flashee par USB */
    }

    if (esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) {
        ESP_LOGI(TAG, "image %s confirmee valide", running_version());
        publish_event("ota", "{\"etape\":\"confirmee\",\"version\":\"%s\"}",
                      running_version());
    } else {
        ESP_LOGE(TAG, "confirmation impossible — retour arriere au reboot");
    }
}

static void ota_task(void *arg)
{
    char *url = (char *)arg;

    ESP_LOGW(TAG, "telechargement depuis %s", url);
    publish_event("ota", "{\"etape\":\"demarree\",\"url\":\"%s\"}", url);

    esp_http_client_config_t http = {
        .url = url,
        .timeout_ms = 15000,
        .keep_alive_enable = true,
    };

    esp_https_ota_config_t ota = {
        .http_config = &http,
    };

    esp_https_ota_handle_t handle = NULL;
    esp_err_t err = esp_https_ota_begin(&ota, &handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_https_ota_begin : %s", esp_err_to_name(err));
        publish_event("ota", "{\"etape\":\"echec\",\"ou\":\"begin\",\"err\":\"%s\"}",
                      esp_err_to_name(err));
        goto fin;
    }

    int dernier_pourcent = -10;
    while (1) {
        err = esp_https_ota_perform(handle);
        if (err != ESP_ERR_HTTPS_OTA_IN_PROGRESS) {
            break;
        }
        int total = esp_https_ota_get_image_size(handle);
        int recu  = esp_https_ota_get_image_len_read(handle);
        if (total > 0) {
            int pct = (recu * 100) / total;
            if (pct >= dernier_pourcent + 10) {
                dernier_pourcent = pct;
                ESP_LOGI(TAG, "%d%% (%d/%d octets)", pct, recu, total);
                publish_event("ota", "{\"etape\":\"progression\",\"pct\":%d}", pct);
            }
        }
    }

    if (err != ESP_OK || !esp_https_ota_is_complete_data_received(handle)) {
        /* Chemin emprunte quand on coupe l'alimentation du serveur ou le
         * reseau en cours de telechargement : l'image est incomplete et
         * ne sera jamais activee. La carte continue sur l'ancienne. */
        ESP_LOGE(TAG, "telechargement incomplet : %s", esp_err_to_name(err));
        publish_event("ota", "{\"etape\":\"echec\",\"ou\":\"download\",\"err\":\"%s\"}",
                      esp_err_to_name(err));
        esp_https_ota_abort(handle);
        goto fin;
    }

    err = esp_https_ota_finish(handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_https_ota_finish : %s", esp_err_to_name(err));
        publish_event("ota", "{\"etape\":\"echec\",\"ou\":\"finish\",\"err\":\"%s\"}",
                      esp_err_to_name(err));
        goto fin;
    }

    ESP_LOGW(TAG, "image installee — redemarrage");
    publish_event("ota", "{\"etape\":\"installee\"}");
    vTaskDelay(pdMS_TO_TICKS(1000));   /* laisser partir le message */
    esp_restart();

fin:
    free(url);
    vTaskDelete(NULL);
}

void ilot_ota_start(const char *url)
{
    char *copie = strdup(url);
    if (!copie) {
        return;
    }
    /* Pile genereuse : la verification d'image et le client HTTP y vivent. */
    xTaskCreate(ota_task, "ota", 8192, copie, 5, NULL);
}
