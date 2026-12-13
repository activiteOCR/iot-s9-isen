/*
 * ilot_enroll.c — Client du service d'enrolement
 *
 * Une seule requete, trois refus possibles, et une regle : on ne
 * reessaie jamais tout seul.
 *
 * Un jeton est a usage unique. S'il a ete consomme, le rejouer donnera
 * toujours le meme refus, aussi longtemps qu'on insiste. Une boucle de
 * reprise automatique produirait un device qui martele la passerelle
 * sans aucune chance d'aboutir, et qui noie dans ses journaux la seule
 * chose utile : le motif du premier refus.
 */
#include <string.h>
#include <stdio.h>
#include "esp_log.h"
#include "esp_http_client.h"
#include "cJSON.h"
#include "ilot_enroll.h"
#include "ilot_identite.h"

static const char *TAG = "enroll";

#define TAILLE_REPONSE 512
#define TAILLE_CORPS   256

static ilot_enroll_erreur_t motif_du_refus(const char *json)
{
    /* Le service renvoie {"erreur": "..."} avec un libelle stable. On
     * le traduit en code plutot que de le reafficher tel quel : le
     * firmware doit pouvoir distinguer ces cas, et un libelle de
     * message n'est pas un contrat. */
    cJSON *racine = cJSON_Parse(json);
    ilot_enroll_erreur_t code = ILOT_ENROLL_REFUS;

    if (racine) {
        cJSON *e = cJSON_GetObjectItemCaseSensitive(racine, "erreur");
        if (cJSON_IsString(e) && e->valuestring) {
            if (strstr(e->valuestring, "inconnu")) {
                code = ILOT_ENROLL_JETON_INCONNU;
            } else if (strstr(e->valuestring, "utilise")) {
                code = ILOT_ENROLL_JETON_CONSOMME;
            } else if (strstr(e->valuestring, "expire")) {
                code = ILOT_ENROLL_JETON_EXPIRE;
            }
        }
        cJSON_Delete(racine);
    }
    return code;
}

static bool extraire_identite(const char *json, ilot_identite_t *out)
{
    cJSON *racine = cJSON_Parse(json);
    if (!racine) {
        return false;
    }

    cJSON *id   = cJSON_GetObjectItemCaseSensitive(racine, "device_id");
    cJSON *mdp  = cJSON_GetObjectItemCaseSensitive(racine, "password");
    cJSON *brk  = cJSON_GetObjectItemCaseSensitive(racine, "broker");
    cJSON *port = cJSON_GetObjectItemCaseSensitive(racine, "port");

    bool ok = cJSON_IsString(id) && cJSON_IsString(mdp) &&
              cJSON_IsString(brk) && cJSON_IsNumber(port);

    if (ok) {
        strlcpy(out->device_id, id->valuestring, sizeof(out->device_id));
        strlcpy(out->mot_de_passe, mdp->valuestring, sizeof(out->mot_de_passe));

        /* Le service renvoie l'hote et le port separement ; c'est ici
         * qu'on en fait l'URI attendue par esp-mqtt. Le nom broker.ilot
         * est resolu par le dnsmasq de la passerelle, donc la meme
         * reponse vaut sur les cinq ilots. */
        snprintf(out->broker_uri, sizeof(out->broker_uri),
                 "mqtt://%s:%d", brk->valuestring, port->valueint);
    }

    cJSON_Delete(racine);
    return ok;
}

ilot_enroll_erreur_t ilot_enroll_demander(const char *jeton,
                                          const char *ssid,
                                          const char *psk,
                                          ilot_identite_t *out)
{
    char corps[TAILLE_CORPS];
    int n = snprintf(corps, sizeof(corps),
                     "{\"token\":\"%s\",\"mac\":\"%s\"}", jeton, ilot_mac());
    if (n < 0 || n >= (int)sizeof(corps)) {
        return ILOT_ENROLL_REPONSE_INVALIDE;
    }

    esp_http_client_config_t cfg = {
        .url = CONFIG_ILOT_ENROLL_URL,
        .method = HTTP_METHOD_POST,
        .timeout_ms = 10000,
    };
    esp_http_client_handle_t cli = esp_http_client_init(&cfg);
    if (!cli) {
        return ILOT_ENROLL_INJOIGNABLE;
    }
    esp_http_client_set_header(cli, "Content-Type", "application/json");

    ilot_enroll_erreur_t resultat;
    char reponse[TAILLE_REPONSE] = { 0 };

    ESP_LOGI(TAG, "presentation du jeton a %s", CONFIG_ILOT_ENROLL_URL);

    esp_err_t err = esp_http_client_open(cli, n);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "connexion impossible : %s", esp_err_to_name(err));
        resultat = ILOT_ENROLL_INJOIGNABLE;
        goto fin;
    }

    if (esp_http_client_write(cli, corps, n) < 0) {
        resultat = ILOT_ENROLL_INJOIGNABLE;
        goto fin;
    }
    if (esp_http_client_fetch_headers(cli) < 0) {
        resultat = ILOT_ENROLL_INJOIGNABLE;
        goto fin;
    }

    int lu = esp_http_client_read_response(cli, reponse, sizeof(reponse) - 1);
    if (lu < 0) {
        lu = 0;
    }
    reponse[lu] = '\0';

    int code = esp_http_client_get_status_code(cli);
    ESP_LOGI(TAG, "reponse %d : %s", code, reponse);

    if (code == 200) {
        if (extraire_identite(reponse, out)) {
            /* ssid et psk viennent du tag, pas du service : il ne les
             * connait pas, et le device doit pouvoir se reassocier seul
             * au prochain demarrage sans qu'on lui represente le tag. */
            strlcpy(out->ssid, ssid, sizeof(out->ssid));
            strlcpy(out->psk, psk, sizeof(out->psk));
            resultat = ILOT_ENROLL_OK;
        } else {
            resultat = ILOT_ENROLL_REPONSE_INVALIDE;
        }
    } else if (code == 403) {
        resultat = motif_du_refus(reponse);
    } else {
        resultat = ILOT_ENROLL_REPONSE_INVALIDE;
    }

fin:
    esp_http_client_close(cli);
    esp_http_client_cleanup(cli);
    return resultat;
}

const char *ilot_enroll_message(ilot_enroll_erreur_t e)
{
    switch (e) {
    case ILOT_ENROLL_OK:
        return "enrole";
    case ILOT_ENROLL_JETON_INCONNU:
        return "jeton inconnu de la passerelle — frappe sur un autre ilot, "
               "ou mal recopie";
    case ILOT_ENROLL_JETON_CONSOMME:
        return "jeton deja utilise par un autre device — en frapper un neuf";
    case ILOT_ENROLL_JETON_EXPIRE:
        return "jeton expire — en frapper un neuf";
    case ILOT_ENROLL_REFUS:
        return "refuse par la passerelle, motif non reconnu";
    case ILOT_ENROLL_INJOIGNABLE:
        return "service d'enrolement injoignable — verifier ilot-enroll "
               "sur la passerelle";
    case ILOT_ENROLL_REPONSE_INVALIDE:
        return "reponse inexploitable du service";
    }
    return "erreur inconnue";
}
