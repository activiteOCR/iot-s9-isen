/*
 * ilot_wifi.c — Association au point d'acces de l'ilot
 *
 * Difference avec le firmware du chantier 1 : le SSID et la cle ne sont
 * plus compiles dans le binaire. Ils arrivent en argument, lus en NVS ou
 * fraichement extraits d'un tag. La pile est donc initialisee d'abord,
 * configuree ensuite — et reconfigurable a chaud.
 */
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "ilot_wifi.h"

static const char *TAG = "wifi";

#define BIT_DEMARRE   BIT0
#define BIT_CONNECTE  BIT1

static EventGroupHandle_t s_events;
static bool s_connected = false;
static bool s_configure = false;   /* une configuration a-t-elle ete posee ? */
static int  s_retries = 0;

static void on_wifi_event(void *arg, esp_event_base_t base,
                          int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        /* On ne se connecte PAS ici, contrairement au firmware du
         * chantier 1 : a cet instant le device ne sait pas encore sur
         * quel reseau aller. C'est ilot_wifi_connecter() qui decide. */
        xEventGroupSetBits(s_events, BIT_DEMARRE);

    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        wifi_event_sta_disconnected_t *e = data;
        s_connected = false;
        xEventGroupClearBits(s_events, BIT_CONNECTE);

        /* Le code de raison est l'information de diagnostic la plus utile
         * du firmware. 15 = echec du handshake WPA, donc mot de passe.
         * 201 = AP introuvable : mauvais SSID, ou hors de portee.
         * Au chantier 2, ces deux codes designent le contenu du tag. */
        ESP_LOGW(TAG, "deconnecte, raison %d (tentative %d)",
                 e->reason, ++s_retries);

        if (s_configure) {
            vTaskDelay(pdMS_TO_TICKS(2000));
            esp_wifi_connect();
        }

    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *e = data;
        s_connected = true;
        s_retries = 0;
        ESP_LOGI(TAG, "IP obtenue : " IPSTR, IP2STR(&e->ip_info.ip));
        xEventGroupSetBits(s_events, BIT_CONNECTE);
    }
}

void ilot_wifi_init(void)
{
    s_events = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID, on_wifi_event, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP, on_wifi_event, NULL, NULL));

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    /* Veille radio desactivee : un device qui dort rate des messages MQTT
     * descendants et fausse les mesures de latence du module supervision.
     * En production on ferait l'inverse, et c'est un arbitrage a discuter. */
    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));

    ESP_ERROR_CHECK(esp_wifi_start());

    /* esp_wifi_connect() appele avant la fin du demarrage de la pile
     * echoue avec ESP_ERR_WIFI_NOT_STARTED. On attend donc l'evenement
     * plutot que de supposer esp_wifi_start() synchrone. */
    xEventGroupWaitBits(s_events, BIT_DEMARRE, pdFALSE, pdTRUE,
                        pdMS_TO_TICKS(5000));
    ESP_LOGI(TAG, "pile Wi-Fi prete, aucun reseau configure");
}

bool ilot_wifi_connecter(const char *ssid, const char *psk,
                         uint32_t timeout_ms)
{
    wifi_config_t cfg = { 0 };
    strlcpy((char *)cfg.sta.ssid, ssid, sizeof(cfg.sta.ssid));
    strlcpy((char *)cfg.sta.password, psk, sizeof(cfg.sta.password));
    cfg.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;

    /* PMF explicite, et c'est volontaire.
     *
     * Le hostapd de la passerelle porte ieee80211w=0 : les trames de
     * gestion protegees sont desactivees, parce que le module Wi-Fi
     * Inventek des cartes ST ne les supporte pas. Si "required" passait
     * a true, le C6 refuserait ce point d'acces et vous verriez une
     * association qui n'aboutit jamais — sans message d'erreur explicite.
     *
     * Les valeurs par defaut d'ESP-IDF ont bouge entre versions : on ne
     * s'y fie pas, on les ecrit. */
    cfg.sta.pmf_cfg.capable  = true;
    cfg.sta.pmf_cfg.required = false;

    /* Une tentative en cours doit etre interrompue avant d'en poser une
     * autre : sans ce drapeau, le gestionnaire de deconnexion relancerait
     * aussitot une connexion vers l'ANCIEN reseau. */
    s_configure = false;
    esp_wifi_disconnect();
    xEventGroupClearBits(s_events, BIT_CONNECTE);
    s_connected = false;
    s_retries = 0;

    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &cfg));
    s_configure = true;

    ESP_LOGI(TAG, "association a %s...", ssid);
    esp_err_t err = esp_wifi_connect();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_wifi_connect : %s", esp_err_to_name(err));
        return false;
    }

    EventBits_t bits = xEventGroupWaitBits(
        s_events, BIT_CONNECTE, pdFALSE, pdTRUE, pdMS_TO_TICKS(timeout_ms));

    return (bits & BIT_CONNECTE) != 0;
}

bool ilot_wifi_is_connected(void)
{
    return s_connected;
}

int ilot_wifi_rssi(void)
{
    wifi_ap_record_t ap;
    if (esp_wifi_sta_get_ap_info(&ap) == ESP_OK) {
        return ap.rssi;
    }
    return 0;
}
