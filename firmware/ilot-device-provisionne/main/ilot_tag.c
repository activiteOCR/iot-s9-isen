/*
 * ilot_tag.c — Source de la charge utile de provisioning
 *
 * Deux implementations derriere une file d'attente unique. Celui qui
 * consomme — la machine a etats — ne sait pas laquelle est active.
 */
#include <string.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "esp_console.h"
#include "esp_system.h"
#include "ilot_tag.h"
#include "ilot_identite.h"

static const char *TAG = "tag";

/* Profondeur 1 : si deux gestes de provisioning se succedent avant que
 * le premier soit traite, le second est perdu plutot que mis en file.
 * C'est voulu. Empiler des gestes produirait un device qui rejoue une
 * configuration peremptoire plusieurs minutes apres qu'on la lui a
 * presentee, ce qui est incomprehensible pour celui qui tient le
 * telephone. */
static QueueHandle_t s_file;

static void deposer(const char *texte, size_t taille)
{
    ilot_charge_t c = { 0 };
    if (taille >= sizeof(c.octets)) {
        taille = sizeof(c.octets) - 1;
    }
    memcpy(c.octets, texte, taille);
    c.taille = taille;

    xQueueOverwrite(s_file, &c);
}

/* --- Commandes de console ------------------------------------------------ */

static int cmd_provision(int argc, char **argv)
{
    if (argc != 4) {
        printf("usage : provision <ssid> <psk> <jeton>\n"
               "exemple : provision ilot-3 iot-s9-ilot-3 46MXFZVHWFNF\n");
        return 1;
    }

    /* On reconstruit le texte NDEF au lieu de passer les trois champs
     * directement a la machine a etats. Le detour n'est pas gratuit : il
     * fait passer la saisie par le meme analyseur que celui qui traitera
     * la memoire du tag. Ce qu'on eprouve ici est donc exactement ce qui
     * tournera avec le ST25DV. */
    char texte[ILOT_TAILLE_CHARGE];
    int n = snprintf(texte, sizeof(texte), "ssid=%s\npsk=%s\ntoken=%s",
                     argv[1], argv[2], argv[3]);
    if (n < 0 || n >= (int)sizeof(texte)) {
        printf("charge utile trop longue\n");
        return 1;
    }

    ESP_LOGI(TAG, "charge utile presentee par la console (%d octets)", n);
    deposer(texte, (size_t)n);
    return 0;
}

static int cmd_oublier(int argc, char **argv)
{
    (void)argc; (void)argv;

    /* Remet le device a l'etat sortie d'usine. Indispensable en seance :
     * sans cette commande, rejouer le provisioning imposerait un
     * effacement complet de la flash et un reflashage. */
    ilot_identite_effacer();
    printf("identite effacee — redemarrage\n");
    vTaskDelay(pdMS_TO_TICKS(300));
    esp_restart();
    return 0;
}

static int cmd_identite(int argc, char **argv)
{
    (void)argc; (void)argv;
    const ilot_identite_t *id = ilot_identite();
    if (!id) {
        printf("device vierge, MAC %s\n", ilot_mac());
        printf("en attente d'un geste de provisioning\n");
        return 0;
    }
    printf("device_id : %s\n", id->device_id);
    printf("ssid      : %s\n", id->ssid);
    printf("broker    : %s\n", id->broker_uri);
    printf("mac       : %s\n", ilot_mac());
    /* Le mot de passe MQTT n'est pas affiche : il n'a aucune raison de
     * transiter par un terminal partage, et l'etudiant n'en a pas besoin
     * — c'est precisement l'interet d'un secret que le device gere seul. */
    return 0;
}

static void console_demarrer(void)
{
    esp_console_repl_t *repl = NULL;
    esp_console_repl_config_t cfg = ESP_CONSOLE_REPL_CONFIG_DEFAULT();
    cfg.prompt = "ilot>";
    cfg.max_cmdline_length = 256;

    /* Le DevKitC-1 expose deux consoles possibles — le pont USB-serie et
     * l'USB natif du C6 — et le choix depend du port utilise et de
     * sdkconfig. On couvre les trois cas plutot que de supposer. */
#if defined(CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG)
    esp_console_dev_usb_serial_jtag_config_t dev =
        ESP_CONSOLE_DEV_USB_SERIAL_JTAG_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_console_new_repl_usb_serial_jtag(&dev, &cfg, &repl));
#elif defined(CONFIG_ESP_CONSOLE_USB_CDC)
    esp_console_dev_usb_cdc_config_t dev =
        ESP_CONSOLE_DEV_USB_CDC_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_console_new_repl_usb_cdc(&dev, &cfg, &repl));
#else
    esp_console_dev_uart_config_t dev = ESP_CONSOLE_DEV_UART_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_console_new_repl_uart(&dev, &cfg, &repl));
#endif

    ESP_ERROR_CHECK(esp_console_register_help_command());

    const esp_console_cmd_t commandes[] = {
        { .command = "provision",
          .help = "Simule l'ecriture d'un tag NFC de provisioning",
          .hint = "<ssid> <psk> <jeton>",
          .func = &cmd_provision },
        { .command = "oublier",
          .help = "Efface l'identite et redemarre (retour a l'etat vierge)",
          .hint = NULL,
          .func = &cmd_oublier },
        { .command = "identite",
          .help = "Affiche l'identite courante du device",
          .hint = NULL,
          .func = &cmd_identite },
    };
    for (size_t i = 0; i < sizeof(commandes) / sizeof(commandes[0]); i++) {
        ESP_ERROR_CHECK(esp_console_cmd_register(&commandes[i]));
    }

    ESP_ERROR_CHECK(esp_console_start_repl(repl));
    ESP_LOGI(TAG, "console active — `help` pour la liste des commandes");
}

/* --- ST25DV : a ecrire quand les cartes seront la ------------------------ */

#if CONFIG_ILOT_SOURCE_ST25DV
static void st25dv_demarrer(void)
{
    /* Ce qu'il restera a faire, et rien d'autre :
     *
     *  1. i2c_master initialise sur les broches choisies, adresse 0x53
     *     pour la zone utilisateur du ST25DV (0x57 pour la zone systeme).
     *  2. Configurer le GPO du tag pour qu'il signale la fin d'ecriture
     *     RF, puis l'installer en interruption sur une GPIO.
     *  3. Dans la tache reveillee par l'interruption : lire l'en-tete
     *     NDEF depuis l'offset 0, en extraire la longueur, lire le
     *     contenu de l'enregistrement texte.
     *  4. Retirer l'octet d'etat et le code de langue en tete du type
     *     texte, puis appeler deposer() avec le reste.
     *
     * Le reste du firmware est deja ecrit pour cette source : rien a
     * modifier au-dela de ce fichier. */
    ESP_LOGE(TAG, "pilote ST25DV pas encore implemente");
    ESP_LOGE(TAG, "choisir la source console dans menuconfig en attendant");
}
#endif

/* --- Interface ----------------------------------------------------------- */

void ilot_tag_demarrer(void)
{
    s_file = xQueueCreate(1, sizeof(ilot_charge_t));
    configASSERT(s_file);

    /* La console est demarree dans tous les cas : meme avec le ST25DV en
     * service, `oublier` et `identite` restent les deux outils de
     * diagnostic de base pendant une seance. */
    console_demarrer();

#if CONFIG_ILOT_SOURCE_ST25DV
    st25dv_demarrer();
#endif
}

bool ilot_tag_attendre(ilot_charge_t *out, uint32_t timeout_ms)
{
    TickType_t attente = (timeout_ms == 0) ? portMAX_DELAY
                                           : pdMS_TO_TICKS(timeout_ms);
    return xQueueReceive(s_file, out, attente) == pdTRUE;
}
