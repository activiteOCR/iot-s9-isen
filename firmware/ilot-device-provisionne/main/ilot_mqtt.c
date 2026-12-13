/*
 * ilot_mqtt.c — Client MQTT, Last Will et commandes descendantes
 */
#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "mqtt_client.h"
#include "ilot_config.h"
#include "ilot_mqtt.h"
#include "ilot_ota.h"
#include "ilot_identite.h"

static const char *TAG = "mqtt";

static esp_mqtt_client_handle_t s_client;
static bool s_connected = false;

/* ilot_device_id() et ilot_topic() vivaient ici au chantier 1, quand
 * l'identite venait de sdkconfig. Elles sont passees dans
 * ilot_identite.c : l'identite n'est plus une constante de compilation
 * mais un etat persistant, et elle a desormais son module. */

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
        if (e->error_handle->error_type == MQTT_ERROR_TYPE_CONNECTION_REFUSED) {
            int rc = e->error_handle->connect_return_code;
            if (rc == MQTT_CONNECTION_REFUSE_NOT_AUTHORIZED ||
                rc == MQTT_CONNECTION_REFUSE_BAD_USERNAME) {
                /* Le broker a REFUSE les identifiants. Deux causes, et
                 * une seule reponse raisonnable.
                 *
                 * Soit le device a ete revoque, soit la passerelle a ete
                 * reinstallee et ne connait plus personne. Dans les deux
                 * cas, il serait tentant d'effacer l'identite et de
                 * repartir en provisioning automatiquement.
                 *
                 * C'est exactement ce qu'il ne faut pas faire. Une
                 * passerelle reinstallee un matin effacerait l'identite
                 * de tous les devices de l'ilot d'un coup, et il
                 * faudrait les reprendre un par un, carte en main.
                 * Une revocation est une decision humaine ; la reponse
                 * l'est aussi.
                 *
                 * Le device le dit donc clairement, et attend. */
                ESP_LOGE(TAG, "AUTHENTIFICATION REFUSEE par le broker (code %d)", rc);
                ESP_LOGE(TAG, "device %s : identifiants revoques, ou passerelle "
                              "reinstallee", ilot_device_id());
                ESP_LOGE(TAG, "le device NE se reprovisionne PAS tout seul — "
                              "presenter un tag, ou taper `oublier`");
                break;
            }
            ESP_LOGE(TAG, "connexion refusee par le broker (code %d)", rc);
            break;
        }
        ESP_LOGE(TAG, "erreur MQTT (type transport %d)",
                 e->error_handle->error_type);
        break;

    default:
        break;
    }
}

void ilot_mqtt_start(void)
{
    const ilot_identite_t *id = ilot_identite();
    if (!id) {
        /* Ne devrait pas arriver : app_main n'arrive ici qu'apres
         * ilot_provisioning_assurer(). On le verifie quand meme, parce
         * qu'un client MQTT demarre sans identifiants produirait un
         * refus du broker dont la cause serait trois niveaux plus haut. */
        ESP_LOGE(TAG, "demarrage MQTT demande sans identite — abandon");
        return;
    }

    static char lwt_topic[64];
    ilot_topic(lwt_topic, sizeof(lwt_topic), ILOT_TOPIC_STATE, NULL);

    esp_mqtt_client_config_t cfg = {
        .broker.address.uri = id->broker_uri,
        .credentials.client_id = id->device_id,

        /* Les identifiants ne sont plus dans le binaire : ils viennent
         * de la NVS, ou le service d'enrolement les a fait ecrire. Deux
         * devices du meme ilot n'ont pas le meme mot de passe, et
         * revoquer l'un n'affecte pas l'autre. */
        .credentials.username = id->device_id,
        .credentials.authentication.password = id->mot_de_passe,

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

    ESP_LOGI(TAG, "client %s -> %s", id->device_id, id->broker_uri);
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
