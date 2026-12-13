# Firmware du device d'îlot

Deux projets ESP-IDF, cible ESP32-C6-DevKitC-1-N8. Ce sont deux états
successifs du même firmware, gardés côte à côte parce que leur
différence est en elle-même un objet du cours.

| Dossier | Version | Utilisé par |
|---|---|---|
| `ilot-device/` | 1.x | chantiers 0, 1 et 4 |
| `ilot-device-provisionne/` | 2.x | chantier 2 et au-delà |

## Ce qui les sépare

Dans la v1, le SSID, la clé WPA, l'identifiant du device et l'URI du
broker sont des entrées de `menuconfig`. Ils sont donc **compilés dans
le binaire**. Conséquence directe : soit on produit un binaire par
device, soit on en produit un seul qui contient la clé de tout l'îlot.

Dans la v2, rien de tout cela n'est dans le binaire. Le device démarre
vierge et reçoit son identité au moment de sa mise en service, par un
geste de provisioning. Le même artefact convient aux cinq îlots et à
tous les devices.

La démonstration tient en deux commandes, et elle vaut mieux qu'un
chapitre :

```powershell
Select-String -Path ilot-device\build\ilot-device.bin -Pattern "ilot-" -Encoding Byte
Select-String -Path ilot-device-provisionne\build\ilot-device.bin -Pattern "ilot-" -Encoding Byte
```

La première rend la clé WPA. La seconde ne rend rien.

## Compilation

```powershell
idf.py set-target esp32c6
idf.py build
idf.py -p COM<x> flash monitor
```

Travaillez depuis un chemin court, hors de tout dossier synchronisé —
OneDrive, Drive, Dropbox. ESP-IDF génère des milliers de fichiers sous
`build/` : un client de synchronisation verrouille des fichiers pendant
que le compilateur écrit dedans, et produit des erreurs d'accès
irreproductibles.

Pour la v2, branchez le câble sur le connecteur sérigraphié **USB**, pas
**UART** : son `sdkconfig.defaults` place la console sur le port USB
natif, qui est le seul à accepter les commandes de provisioning.

`build/` et `sdkconfig` ne sont pas versionnés — voir `.gitignore`.
`sdkconfig.defaults`, lui, l'est : c'est le réglage commun à tous les
postes.
