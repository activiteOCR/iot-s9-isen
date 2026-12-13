/*
 * ilot_identite.c — Identite persistante du device
 *
 * Avant le chantier 2, l'identite du device et la cle du Wi-Fi vivaient
 * dans sdkconfig, donc dans le binaire. Deux consequences qu'on peut
 * faire constater aux etudiants plutot que leur raconter :
 *
 *   - un binaire par device, ou un binaire qui contient la cle de tout
 *     l'ilot ; dans les deux cas la distribution devient un probleme
 *   - `strings firmware.bin | grep -i psk` suffit a lire la cle
 *
 * Ici le binaire ne contient plus rien. Il est identique sur les cinq
 * ilots et sur tous les devices, et ce qu'il devient depend uniquement
 * de ce qu'on lui a ecrit en NVS au moment du provisioning.
 */
#include <string.h>
#include <stdio.h>
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "ilot_identite.h"
#include "ilot_config.h"

static const char *TAG = "identite";

/* Espace de noms NVS dedie : `nvs_flash_erase()` global effacerait aussi
 * les donnees de la pile Wi-Fi. Un espace a nous rend l'effacement
 * selectif possible. */
#define NS "ilot"

static ilot_identite_t s_identite;
static bool s_provisionne = false;

/* --- Lecture ------------------------------------------------------------- */

static bool lire_chaine(nvs_handle_t h, const char *cle, char *out, size_t taille)
{
    size_t n = taille;
    esp_err_t err = nvs_get_str(h, cle, out, &n);
    if (err != ESP_OK) {
        ESP_LOGD(TAG, "cle '%s' absente (%s)", cle, esp_err_to_name(err));
        return false;
    }
    return true;
}

bool ilot_identite_charger(ilot_identite_t *out)
{
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READONLY, &h) != ESP_OK) {
        ESP_LOGI(TAG, "aucune identite enregistree — device vierge");
        s_provisionne = false;
        return false;
    }

    ilot_identite_t tmp = { 0 };
    bool complet =
        lire_chaine(h, "device_id", tmp.device_id,    sizeof(tmp.device_id)) &&
        lire_chaine(h, "mdp",       tmp.mot_de_passe, sizeof(tmp.mot_de_passe)) &&
        lire_chaine(h, "broker",    tmp.broker_uri,   sizeof(tmp.broker_uri)) &&
        lire_chaine(h, "ssid",      tmp.ssid,         sizeof(tmp.ssid)) &&
        lire_chaine(h, "psk",       tmp.psk,          sizeof(tmp.psk));
    nvs_close(h);

    if (!complet) {
        /* Identite partielle : coupure d'alimentation pendant l'ecriture,
         * ou version anterieure du firmware. On la traite comme absente
         * plutot que de demarrer sur une configuration bancale. */
        ESP_LOGW(TAG, "identite incomplete en NVS — traitee comme absente");
        s_provisionne = false;
        return false;
    }

    s_identite = tmp;
    s_provisionne = true;
    if (out) {
        *out = tmp;
    }
    ESP_LOGI(TAG, "identite chargee : %s sur %s via %s",
             tmp.device_id, tmp.ssid, tmp.broker_uri);
    return true;
}

/* --- Ecriture ------------------------------------------------------------ */

bool ilot_identite_enregistrer(const ilot_identite_t *id)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open(NS, NVS_READWRITE, &h);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "ouverture NVS impossible : %s", esp_err_to_name(err));
        return false;
    }

    /* L'ordre des `nvs_set_str` est sans importance : rien n'est visible
     * avant `nvs_commit`. En revanche l'identifiant est ecrit en dernier
     * dans la lecture ci-dessus, pas ici — c'est le commit qui fait la
     * transaction, pas l'ordre des champs. */
    bool ok =
        nvs_set_str(h, "device_id", id->device_id)    == ESP_OK &&
        nvs_set_str(h, "mdp",       id->mot_de_passe) == ESP_OK &&
        nvs_set_str(h, "broker",    id->broker_uri)   == ESP_OK &&
        nvs_set_str(h, "ssid",      id->ssid)         == ESP_OK &&
        nvs_set_str(h, "psk",       id->psk)          == ESP_OK &&
        nvs_commit(h)                                 == ESP_OK;
    nvs_close(h);

    if (!ok) {
        ESP_LOGE(TAG, "ecriture de l'identite echouee");
        return false;
    }

    s_identite = *id;
    s_provisionne = true;
    ESP_LOGI(TAG, "identite enregistree : %s", id->device_id);
    return true;
}

void ilot_identite_effacer(void)
{
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READWRITE, &h) == ESP_OK) {
        nvs_erase_all(h);
        nvs_commit(h);
        nvs_close(h);
    }
    memset(&s_identite, 0, sizeof(s_identite));
    s_provisionne = false;
    ESP_LOGW(TAG, "identite effacee — le device est redevenu vierge");
}

const ilot_identite_t *ilot_identite(void)
{
    return s_provisionne ? &s_identite : NULL;
}

/* --- Identifiants derives ------------------------------------------------ */

const char *ilot_mac(void)
{
    static char mac[18] = { 0 };
    if (mac[0]) {
        return mac;
    }
    uint8_t b[6];
    esp_read_mac(b, ESP_MAC_WIFI_STA);
    snprintf(mac, sizeof(mac), "%02x:%02x:%02x:%02x:%02x:%02x",
             b[0], b[1], b[2], b[3], b[4], b[5]);
    return mac;
}

const char *ilot_device_id(void)
{
    if (s_provisionne) {
        return s_identite.device_id;
    }

    /* Device vierge : un identifiant provisoire derive de la MAC, utilise
     * uniquement pour les journaux. Il coincide avec celui que le service
     * d'enrolement attribuera — les trois derniers octets de la MAC — ce
     * qui permet de reconnaitre le device dans les traces avant meme
     * qu'il ait une identite. */
    static char provisoire[ILOT_TAILLE_ID] = { 0 };
    if (!provisoire[0]) {
        uint8_t b[6];
        esp_read_mac(b, ESP_MAC_WIFI_STA);
        snprintf(provisoire, sizeof(provisoire), "dev-%02x%02x%02x",
                 b[3], b[4], b[5]);
    }
    return provisoire;
}

void ilot_topic(char *out, size_t len, const char *prefix, const char *suffix)
{
    if (suffix) {
        snprintf(out, len, "%s/%s/%s", prefix, ilot_device_id(), suffix);
    } else {
        snprintf(out, len, "%s/%s", prefix, ilot_device_id());
    }
}
