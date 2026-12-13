---
id: device
title: 3. Le device s'enrôle lui-même
sidebar_position: 5
---

# Le device s'enrôle lui-même

**45 minutes.** Ce que vous venez de faire au `curl`, la carte va le faire
seule.

## Flasher le firmware v2

Branchez la carte sur le connecteur sérigraphié **USB**, pas **UART**. Le
firmware v2 place sa console sur le port USB natif, et c'est par là que
passeront vos commandes.

```powershell
cd C:\esp\ilot-device-provisionne
idf.py -p COM<x> flash monitor
```

Le numéro de port n'est pas celui du chantier 1 si vous changez de connecteur.
Dans le gestionnaire de périphériques, cherchez **USB JTAG/serial debug
unit**.

## Un device qui ne sait rien

```text
=== firmware d'ilot, MAC 10:51:db:03:8d:3c ===
tag: console active — `help` pour la liste des commandes
ota: demarrage sur ota_0, version 1.0.0, etat valide
wifi: pile Wi-Fi prete, aucun reseau configure
identite: aucune identite enregistree — device vierge
provisioning: device vierge (MAC ...) — en attente d'un tag
ilot>
```

La carte s'arrête là. Elle n'a ni réseau, ni nom, ni secret, et elle attendra
indéfiniment. **C'est l'état normal d'un objet qui sort de production.**

Notez l'ordre : la console est ouverte *avant* tout ce qui peut bloquer. Un
firmware qui ne rend la main qu'une fois connecté est indiagnosticable
précisément quand on en a besoin.

Trois commandes sont disponibles :

```
identite     ce que la carte sait d'elle-meme
provision    lui presenter un tag
oublier      effacer son identite et redemarrer
```

Essayez `identite` : MAC, et rien d'autre.

## Le geste de provisioning

Frappez un jeton neuf sur la passerelle, relevez la clé WPA de votre îlot,
puis au prompt `ilot>` :

```
provision ilot-<N> <cle_wpa> <jeton>
```

:::info[Ce que cette commande remplace]
Dans le produit fini, ces trois valeurs sont écrites par un téléphone dans un
tag NFC collé sur l'objet, et la carte les lit par son bus I²C. Le tag est
alimenté par le champ radio : on peut provisionner un objet **scellé et non
alimenté**, à travers son boîtier.

La commande `provision` ne court-circuite pas l'analyseur : elle reconstruit
exactement le même texte et le lui soumet. Ce que vous éprouvez ici est ce qui
tournera avec le tag.
:::

Suivez l'enchaînement dans le moniteur :

```text
tag: charge utile presentee par la console (48 octets)
provisioning: tag lu : ssid=ilot-3, jeton 46MX… (48 octets de charge)
wifi: association a ilot-3...
wifi: IP obtenue : 192.168.30.84
enroll: presentation du jeton a http://broker.ilot:8081/enroll
enroll: reponse 200 : {"device_id": "dev-038d3c", ...}
identite: identite enregistree : dev-038d3c
provisioning: device provisionne : dev-038d3c
mqtt: connecte au broker
mqtt: abonne a cmd/dev-038d3c/#
```

:::tip[Vérification]
Sur votre poste, la télémétrie arrive sous `ilot<N>/tel/dev-xxxxxx/...`, et
l'état `online` apparaît. C'est le deuxième livrable.
:::

Remarquez que le jeton n'est journalisé que sous la forme `46MX…`. Il est à
usage unique, donc le voler après coup ne sert à rien — mais une trace de
séance recopiée dans un rapport n'a aucune raison de le contenir.

## La preuve que ça tient

Un device provisionné n'est pas un device configuré à la main : il doit
repartir seul.

**Redémarrez la carte** — bouton RESET, ou débranchez et rebranchez.

:::tip[Vérification]
`identite chargee : dev-xxxxxx sur ilot-N via mqtt://broker.ilot:1883`, puis
association et reconnexion, **sans qu'on lui présente quoi que ce soit**.
C'est toute la différence entre provisionner et configurer.
:::

Puis l'inverse. Au prompt :

```
oublier
```

La carte redevient vierge et redémarre en attente. C'est le retour à l'état
d'usine — celui qu'on applique avant d'envoyer un objet en réparation, ou de
le céder.

Réenrôlez-la avec un jeton neuf pour la suite du chantier.

## Questions

1. Vous essayez de réenrôler la carte avec le jeton déjà utilisé. Que
   répond-elle, et à quel moment précis de la séquence ?

2. Vous vous trompez d'un caractère dans la clé WPA. Quel code de raison
   apparaît dans le journal Wi-Fi ? Et avec un SSID faux ?

3. La carte est provisionnée, puis vous éteignez la passerelle. Que fait-elle ?
   Combien de temps ? Lisez `ilot_provisioning.c` pour répondre.

4. Pourquoi le firmware enregistre-t-il le SSID et la clé en mémoire non
   volatile, alors que le service d'enrôlement ne les lui a pas donnés ?

5. Une coupure d'alimentation survient entre la réponse du service et
   l'écriture en mémoire. Dans quel état se retrouve le device, et que
   faut-il faire ? Le code prévoit ce cas : trouvez où.
