/*
 * ilot_mqtt.c — Client MQTT, Last Will et commandes descendantes
 */
#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "mqtt_client.h"
#include "esp_mac.h"
#include "ilot_config.h"
#include "ilot_mqtt.h"
#include "ilot_ota.h"

static const char *TAG = "mqtt";

static esp_mqtt_client_handle_t s_client;
static bool s_connected = false;

const char *ilot_device_id(void)
{
    static char id[20] = { 0 };
    if (id[0]) {
        return id;
    }
    if (strlen(CONFIG_ILOT_DEVICE_ID) > 0) {
        strlcpy(id, CONFIG_ILOT_DEVICE_ID, sizeof(id));
    } else {
        uint8_t mac[6];
        esp_read_mac(mac, ESP_MAC_WIFI_STA);
        snprintf(id, sizeof(id), "dev-%02x%02x%02x", mac[3], mac[4], mac[5]);
    }
    return id;
}

void ilot_topic(char *out, size_t len, const char *prefix, const char *suffix)
{
    if (suffix) {
        snprintf(out, len, "%s/%s/%s", prefix, ilot_device_id(), suffix);
    } else {
        snprintf(out, len, "%s/%s", prefix, ilot_device_id());
    }
}

static void on_command(const char *topic, int topic_len,
                       const char *data, int data_len)
{
    /* cmd/<id>/ota : la charge utile est le nom du binaire sur le serveur
     * de firmware de la passerelle. On construit l'URL complete ici pour
     * que l'operateur n'ait pas a connaitre l'adresse de SA passerelle. */
    if (topic_len > 4 && memcmp(topic + topic_len - 4, "/ota", 4) == 0) {
        char url[160];
        char name[96];
        int n = data_len < (int)sizeof(name) - 1 ? data_len : (int)sizeof(name) - 1;
        memcpy(name, data, n);
        name[n] = '\0';

        snprintf(url, sizeof(url), "http://broker.ilot:8080/%s", name);
        ESP_LOGW(TAG, "commande OTA recue : %s", url);
        ilot_ota_start(url);
        return;
    }

    ESP_LOGI(TAG, "commande inconnue (%.*s)", topic_len, topic);
}

static void on_mqtt_event(void *handler_args, esp_event_base_t base,
                          int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t e = event_data;

    switch ((esp_mqtt_event_id_t)event_id) {

    case MQTT_EVENT_CONNECTED: {
        s_connected = true;
        ESP_LOGI(TAG, "connecte au broker");

        /* Etat en ligne, retenu : un superviseur qui s'abonne apres coup
         * recoit immediatement le dernier etat connu, sans attendre le
         * prochain message. C'est le pendant du Last Will. */
        char topic[64];
        ilot_topic(topic, sizeof(topic), ILOT_TOPIC_STATE, NULL);
        esp_mqtt_client_publish(s_client, topic, "online", 0, 1, true);

        /* Abonnement aux commandes destinees a CE device uniquement. */
        ilot_topic(topic, sizeof(topic), ILOT_TOPIC_COMMAND, "#");
        esp_mqtt_client_subscribe(s_client, topic, 1);
        ESP_LOGI(TAG, "abonne a %s", topic);

        ilot_ota_report_boot();
        break;
    }

    case MQTT_EVENT_DISCONNECTED:
        s_connected = false;
        ESP_LOGW(TAG, "deconnecte du broker");
        break;

    case MQTT_EVENT_DATA:
        on_command(e->topic, e->topic_len, e->data, e->data_len);
        break;

    case MQTT_EVENT_ERROR:
        ESP_LOGE(TAG, "erreur MQTT (type transport %d)",
                 e->error_handle->error_type);
        break;

    default:
        break;
    }
}

void ilot_mqtt_start(void)
{
    static char lwt_topic[64];
    ilot_topic(lwt_topic, sizeof(lwt_topic), ILOT_TOPIC_STATE, NULL);

    esp_mqtt_client_config_t cfg = {
        .broker.address.uri = CONFIG_ILOT_BROKER_URI,
        .credentials.client_id = ilot_device_id(),

        /* Last Will : le broker publie ce message si le device disparait
         * sans se deconnecter proprement — coupure d'alimentation, perte
         * radio, plantage. C'est ce qui rend l'alerte "device muet"
         * ecrivable en une requete cote supervision.
         *
         * Retenu, comme le "online" : les deux occupent le meme topic et
         * se remplacent l'un l'autre. */
        .session.last_will = {
            .topic  = lwt_topic,
            .msg    = "offline",
            .qos    = 1,
            .retain = 1,
        },

        /* 30 s de keepalive : le broker declare le device perdu environ
         * 45 s apres sa derniere trame. A mettre en regard de la periode
         * de telemetrie au moment de regler les alertes. */
        .session.keepalive = 30,
    };

    s_client = esp_mqtt_client_init(&cfg);
    esp_mqtt_client_register_event(s_client, ESP_EVENT_ANY_ID,
                                   on_mqtt_event, NULL);
    esp_mqtt_client_start(s_client);

    ESP_LOGI(TAG, "client %s -> %s", ilot_device_id(), CONFIG_ILOT_BROKER_URI);
}

bool ilot_mqtt_is_connected(void)
{
    return s_connected;
}

int ilot_mqtt_publish(const char *prefix, const char *suffix,
                      const char *payload, int qos, bool retain)
{
    if (!s_connected) {
        return -1;
    }
    char topic[64];
    ilot_topic(topic, sizeof(topic), prefix, suffix);
    return esp_mqtt_client_publish(s_client, topic, payload, 0, qos, retain);
}
