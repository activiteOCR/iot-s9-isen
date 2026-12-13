/*
 * ilot_provisioning.c — Mise en service du device
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "ilot_provisioning.h"
#include "ilot_identite.h"
#include "ilot_ndef.h"
#include "ilot_tag.h"
#include "ilot_enroll.h"
#include "ilot_wifi.h"

static const char *TAG = "provisioning";

/* Association : 30 s suffisent largement sur un ilot sain. Au-dela, ce
 * n'est pas de la lenteur, c'est que quelque chose ne va pas — mauvaise
 * cle, passerelle eteinte, device hors de portee. */
#define ASSOCIATION_MS   30000

/* Avant de retenter une association qui vient d'echouer, on laisse une
 * fenetre pendant laquelle un nouveau tag peut etre presente. C'est ce
 * qui permet de reparer un device mal provisionne sans le reflasher. */
#define FENETRE_REPROV_MS 30000

/* Traite une charge utile presentee au device.
 * Laisse le Wi-Fi associe en cas de succes. */
static bool traiter_charge(const ilot_charge_t *c)
{
    ilot_ndef_t t;
    ilot_ndef_erreur_t e = ilot_ndef_analyser(c->octets, c->taille, &t);
    if (e != ILOT_NDEF_OK) {
        ESP_LOGE(TAG, "charge utile inexploitable : %s", ilot_ndef_message(e));
        return false;
    }

    /* Le jeton n'est jamais journalise en entier. Il est a usage unique,
     * donc le voler apres coup ne sert a rien — mais une trace de seance
     * recopiee dans un rapport n'a aucune raison de le contenir. */
    ESP_LOGI(TAG, "tag lu : ssid=%s, jeton %.4s… (%d octets de charge)",
             t.ssid, t.jeton, (int)c->taille);

    if (!ilot_wifi_connecter(t.ssid, t.psk, ASSOCIATION_MS)) {
        ESP_LOGE(TAG, "association a %s impossible", t.ssid);
        ESP_LOGE(TAG, "verifier la cle inscrite dans le tag, et que la "
                      "passerelle de cet ilot est allumee");
        return false;
    }

    ilot_identite_t id = { 0 };
    ilot_enroll_erreur_t r = ilot_enroll_demander(t.jeton, t.ssid, t.psk, &id);
    if (r != ILOT_ENROLL_OK) {
        ESP_LOGE(TAG, "enrolement refuse : %s", ilot_enroll_message(r));
        return false;
    }

    if (!ilot_identite_enregistrer(&id)) {
        ESP_LOGE(TAG, "identite obtenue mais non enregistree");
        /* Cas rare et desagreable : le jeton vient d'etre consomme cote
         * passerelle, mais le device n'a rien garde. Il faudra en
         * frapper un autre. On le dit explicitement, sinon l'etudiant
         * rejouera le meme et recevra "jeton deja utilise" sans
         * comprendre pourquoi. */
        ESP_LOGE(TAG, "le jeton a ete consomme malgre tout — en frapper un neuf");
        return false;
    }

    ESP_LOGI(TAG, "device provisionne : %s", id.device_id);
    return true;
}

const ilot_identite_t *ilot_provisioning_assurer(void)
{
    ilot_identite_t id;
    bool connu = ilot_identite_charger(&id);

    while (1) {
        ilot_charge_t c;

        if (connu) {
            if (ilot_wifi_connecter(id.ssid, id.psk, ASSOCIATION_MS)) {
                return ilot_identite();
            }

            ESP_LOGE(TAG, "association a %s impossible avec l'identite "
                          "enregistree", id.ssid);
            ESP_LOGW(TAG, "presenter un tag pour reprovisionner, ou taper "
                          "`oublier` pour revenir a l'etat vierge");

            /* On ne reprovisionne pas tout seul, et surtout on n'efface
             * rien. Une passerelle eteinte le temps d'une pause ne doit
             * pas effacer l'identite des devices de l'ilot : ils
             * repartiraient tous vierges, et il faudrait les reprendre
             * un par un. On retente, indefiniment, en laissant la porte
             * ouverte a une intervention humaine. */
            if (ilot_tag_attendre(&c, FENETRE_REPROV_MS) && traiter_charge(&c)) {
                return ilot_identite();
            }
            continue;
        }

        ESP_LOGW(TAG, "device vierge (MAC %s) — en attente d'un tag",
                 ilot_mac());

        /* Attente indefinie, et sans consommation particuliere : c'est
         * l'etat d'un objet qui sort de production et attend sa mise en
         * service. Rien ne presse, rien ne doit se degrader. */
        if (ilot_tag_attendre(&c, 0) && traiter_charge(&c)) {
            return ilot_identite();
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
