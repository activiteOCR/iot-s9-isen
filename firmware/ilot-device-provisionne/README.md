# Firmware de référence — device d'îlot

ESP32-C6-DevKitC-1-N8, ESP-IDF v5.5.x, Windows natif.

Squelette que les binômes font évoluer au fil des chantiers : provisioning
par tag NFC, connexion Wi-Fi, MQTT authentifié avec Last Will, télémétrie
synthétique, et OTA A/B avec retour arrière.

## Ce que fait le firmware au démarrage

```
NVS → console → état OTA → pile Wi-Fi → provisioning
    → MQTT → télémétrie → confirmation de l'image
```

Deux propriétés tiennent dans cet ordre.

**La console est ouverte avant tout ce qui peut bloquer.** Un device qui attend
un tag, ou qui n'arrive pas à s'associer, reste pilotable. Un firmware qui ne
rend la main qu'une fois connecté est indiagnosticable précisément quand on en
a besoin.

**La confirmation de l'image arrive en dernier**, après une période de
fonctionnement nominal. Une image qui démarre mais n'arrive pas à se connecter
n'atteint jamais cette ligne : au prochain redémarrage, le bootloader revient
de lui-même à la version précédente. Confirmer dès les premières lignes de
`app_main()` — l'erreur que font la plupart des exemples en ligne —
reviendrait à valider n'importe quelle image capable de démarrer, y compris
une qui ne sert plus à rien.

## Le binaire ne contient plus aucun secret

C'est le basculement du chantier 2, et il se constate plutôt qu'il ne se
raconte :

```powershell
Select-String -Path build\ilot-device.bin -Pattern "ilot-" -Encoding Byte
```

Sur le firmware du chantier 1, cette commande rendait le SSID et la clé WPA de
l'îlot. Sur celui-ci, elle ne rend rien : l'identité et les secrets vivent en
NVS, écrits au moment du provisioning. Le même binaire convient donc aux cinq
îlots et à tous les devices — un seul artefact à construire, à signer et à
distribuer.

## Les deux états du device

| État | Contenu de la NVS | Comportement |
|---|---|---|
| **Vierge** | rien | attend indéfiniment qu'on lui présente un tag |
| **Provisionné** | identifiant, mot de passe, broker, SSID, clé | se réassocie et se reconnecte seul à chaque démarrage |

Le passage de l'un à l'autre : le tag fournit `ssid`, `psk` et un jeton à usage
unique ; le device s'associe, présente le jeton au service d'enrôlement de la
passerelle, reçoit une identité MQTT qui n'appartient qu'à lui, et l'enregistre.

Il ne revient **jamais** à l'état vierge tout seul. Ni sur un refus
d'authentification, ni sur une association impossible. Une passerelle
réinstallée un matin effacerait sinon l'identité de tous les devices de l'îlot
d'un coup, et il faudrait les reprendre un par un, carte en main. La révocation
est une décision humaine ; la réponse l'est aussi.

## Commandes de console

Tapées dans `idf.py monitor`, disponibles dans les deux états.

| Commande | Effet |
|---|---|
| `provision <ssid> <psk> <jeton>` | simule l'écriture d'un tag NFC |
| `identite` | affiche l'identité courante (sans le mot de passe) |
| `oublier` | efface l'identité et redémarre |
| `help` | liste les commandes |

`provision` ne court-circuite pas l'analyseur : elle reconstruit le même texte
NDEF qu'un tag et le lui soumet. Ce qu'on éprouve à la console est donc
exactement ce qui tournera avec le ST25DV.

## Source du provisioning

Dans `menuconfig`, « Source de la charge utile de provisioning » :

- **Console** — par défaut, aucun matériel nécessaire
- **ST25DV (I²C)** — pilote à écrire, squelette commenté dans `ilot_tag.c`

Les deux implémentations déposent dans la même file d'attente. Le reste du
firmware — analyse, enrôlement, stockage, machine à états — ne sait pas d'où
vient la charge utile et n'aura pas une ligne à changer le jour de la bascule.

## Tests hors cible

```bash
cd test && ./lancer.sh
```

Compile et éprouve l'analyseur de charge utile avec `gcc`, désinfecteurs
activés, sans carte ni chaîne de compilation croisée. C'est la seule partie du
firmware qui traite une entrée extérieure non fiable — ce qu'un téléphone a
écrit dans un tag — donc la seule qui mérite d'être maltraitée
systématiquement : fins de ligne Windows, valeurs contenant un `=`, champs
manquants, dépassements, tampon non terminé par un zéro.

## Topics publiés

| Topic | QoS | Retenu | Contenu |
|---|---|---|---|
| `tel/<id>/temperature` | 0 | non | `{"value":21.43}` synthétique |
| `tel/<id>/humidite` | 0 | non | `{"value":47.2}` synthétique |
| `tel/<id>/rssi` | 0 | non | `{"value":-54}` réel |
| `tel/<id>/uptime` | 0 | non | `{"value":812}` réel, secondes |
| `evt/<id>/boot` | 1 | non | version, partition, état de l'image |
| `evt/<id>/ota` | 1 | non | étapes de la mise à jour |
| `st/<id>` | 1 | **oui** | `online` / `offline` par Last Will |

Abonné à `cmd/<id>/#`. La charge utile de `cmd/<id>/ota` est le nom du binaire
sur le serveur de firmware de la passerelle, pas une URL complète : le device
construit `http://broker.ilot:8080/<nom>` lui-même.

## Build et flash

```powershell
idf.py set-target esp32c6
idf.py menuconfig          # → Configuration de l'ilot
idf.py build
idf.py -p COM5 flash monitor
```

Branchez le câble sur le **port USB natif**, pas sur le port UART : aucun
pilote à installer, ce qui évite vingt installations de CP210x en début de
séance.

Dans `menuconfig`, section « Configuration de l'îlot », il ne reste que trois
entrées : l'URL du service d'enrôlement, la source du provisioning, et la
période de télémétrie. Le SSID, la clé, le numéro d'îlot et l'identifiant du
device en ont disparu — c'est le sujet du chantier 2.

Après le flash, le device est vierge. Pour le mettre en service :

```
ilot> provision ilot-3 iot-s9-ilot-3 46MXFZVHWFNF
```

Le jeton se frappe sur la passerelle avec `sudo mint-token -n 1`. Casse,
espaces et tirets sont ignorés à la réception.

## Partitions

8 Mo découpés en deux emplacements applicatifs de 3 Mo. Le firmware tourne sur
l'un, la mise à jour s'écrit dans l'autre, `otadata` retient lequel démarrer.

```
nvs       0x009000    24 Ko
otadata   0x00F000     8 Ko
phy_init  0x011000     4 Ko
ota_0     0x020000     3 Mo
ota_1     0x320000     3 Mo
storage   0x620000   1,9 Mo
```

Les deux options qui rendent le TP possible sont dans `sdkconfig.defaults` :

- `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE` — sans elle, une image fraîchement
  installée est considérée valide dès le premier démarrage et le bootloader ne
  reviendra **jamais** en arrière
- `CONFIG_ESP_HTTPS_OTA_ALLOW_HTTP` — le serveur de la passerelle est en HTTP
  sur un réseau isolé

## Déclencher une mise à jour

Déposer le binaire sur la passerelle :

```bash
scp build/ilot-device.bin isen-iot@192.168.N0.1:/srv/firmware/v1.1.0.bin
```

Puis publier la commande :

```bash
mosquitto_pub -h 192.168.N0.1 -t cmd/dev01/ota -m "v1.1.0.bin"
```

Suivre la progression sur `evt/dev01/ota` : `demarree`, `progression` tous les
10 %, puis `installee` et redémarrage.

## Les deux manipulations qui font le TP

**Casser le téléchargement.** Couper l'alimentation de la carte, ou arrêter
nginx sur la passerelle, à mi-parcours. L'image incomplète n'est jamais
activée et la carte continue sur l'ancienne version. Trois tentatives sur
trois doivent se comporter de la même façon.

**Casser l'image.** Compiler une version dont le SSID est volontairement faux,
la déployer, observer le redémarrage, puis le retour arrière automatique au
démarrage suivant. C'est la démonstration qui justifie tout le schéma A/B —
et la seule façon de faire comprendre pourquoi la confirmation est en fin de
séquence.

## Points de vigilance

**Le PMF est fixé explicitement** dans `ilot_wifi.c` : `capable = true`,
`required = false`. Le hostapd de la passerelle porte `ieee80211w=0` pour
rester compatible avec les cartes ST. Si `required` passait à `true`, le C6
refuserait le point d'accès avec une association qui n'aboutit jamais, sans
message d'erreur explicite. Les valeurs par défaut d'ESP-IDF ont bougé entre
versions : on ne s'y fie pas.

**Les codes de raison de déconnexion** sont journalisés tels quels. 15 signale
un échec de handshake WPA, donc une clé erronée ; 201 un point d'accès
introuvable, donc un SSID faux ou une carte hors de portée. C'est
l'information de diagnostic la plus utile du firmware, et elle vaut d'être
montrée aux étudiants dès le premier chantier.

**La veille radio est désactivée.** Un device qui dort rate des messages
descendants et fausse les mesures de latence. En production on ferait
l'inverse : c'est un arbitrage à discuter en séance, pas un réglage à subir.

**La télémétrie est synthétique.** Un capteur réel donnerait des valeurs que
personne ne peut faire varier à la demande. Ici l'enseignant provoque une
dérive, un plateau ou une panne franche au moment où il veut que la
supervision réagisse. Seuls le RSSI et le temps de fonctionnement sont réels —
ce sont les deux qui servent au diagnostic.

**Le JSON doit rester plat.** Telegraf attend un objet sur les topics `tel/`.
Une valeur brute comme `21.4` est ignorée en silence, sans erreur visible :
piège classique, et bon rappel qu'un collecteur silencieux n'est pas un
collecteur qui fonctionne.

**Le jeton n'est jamais journalisé en entier.** Quatre caractères suffisent à
le reconnaître dans une trace. Il est à usage unique, donc le voler après coup
ne sert à rien — mais une sortie de séance recopiée dans un rapport n'a aucune
raison de le contenir.

**Un refus d'authentification MQTT ne déclenche aucune reprise.** Le device le
signale en clair et attend. C'est volontaire : voir plus haut.
