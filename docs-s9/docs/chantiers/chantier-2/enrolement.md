---
id: enrolement
title: 2. Le cycle d'enrôlement, à la main
sidebar_position: 4
---

# Le cycle d'enrôlement, à la main

**40 minutes.** Avant de demander à une carte de faire quelque chose, faites-le
vous-même. Vous saurez ensuite distinguer ce qui vient du device de ce qui
vient du service.

## Mettre la passerelle en mode authentifié

Sur votre passerelle :

```bash
cd ~/ilot-s9/pi/provisioning
chmod +x *.py *.sh
sudo ./install-provisioning.sh <N>
```

où `<N>` est le numéro de votre îlot.

**Notez le mot de passe `admin` affiché à la fin.** Il n'est montré qu'une
fois, et sans lui vos propres commandes de diagnostic seront refusées.

L'installeur fait deux choses. Il met en service `ilot-enroll`, qui écoute sur
le port 8081. Et il bascule le broker en `allow_anonymous false` : à partir de
cet instant, plus personne ne publie sans identifiants.

Constatez-le immédiatement :

```bash
mosquitto_pub -h localhost -t tel/test/x -m '{"value":1}'
```

:::tip[Vérification]
`Connection Refused: not authorised.` — la même commande fonctionnait il y a
une minute. Et votre device du chantier 1 vient de tomber hors service.
:::

## Frapper un jeton

```bash
sudo mint-token -n 1
```

Vous obtenez une chaîne de douze caractères, valable soixante minutes, par
exemple `46MXFZVHWFNF`. Le service affiche aussi le format qu'attend le
firmware :

```
ssid=ilot-3
psk=<cle de l'ilot>
token=46MXFZVHWFNF
```

Ces trois lignes sont ce qu'un téléphone écrira dans le tag NFC du device.
Pour l'instant, c'est vous qui les transportez.

Inspectez l'état des jetons :

```bash
sudo mint-token --liste
```

## Échanger le jeton contre une identité

Simulez ce que fera la carte. L'adresse MAC est arbitraire à ce stade :

```bash
curl -s -X POST http://localhost:8081/enroll \
  -H 'Content-Type: application/json' \
  -d '{"token":"46MXFZVHWFNF","mac":"AA:BB:CC:11:22:33"}'
```

```json
{"device_id": "dev-112233", "password": "...", "broker": "broker.ilot", "port": 1883}
```

:::tip[Vérification]
Vous recevez un identifiant dérivé de la MAC, un mot de passe, et l'adresse du
broker. Notez le mot de passe.
:::

Vérifiez que ces identifiants valent quelque chose. Les deux commandes
suivantes ne diffèrent que par deux options :

```bash
mosquitto_pub -h localhost -t tel/dev-112233/temperature -m '{"value":21.4}'
mosquitto_pub -h localhost -u dev-112233 -P '<mot_de_passe>' \
              -t tel/dev-112233/temperature -m '{"value":21.4}'
```

La première est refusée, la seconde passe sans un mot. Gardez un abonné ouvert
sur votre poste pour voir arriver la seconde :

```powershell
docker compose exec mosquitto mosquitto_sub -t 'ilot<N>/#' -v
```

## Les trois refus

C'est le cœur de l'étape. Un jeton qui ne vaut qu'une fois et qui expire change
complètement ce qu'un attaquant peut en faire.

**Le rejeu.** Reprenez le même jeton avec une autre MAC :

```bash
curl -s -X POST http://localhost:8081/enroll \
  -H 'Content-Type: application/json' \
  -d '{"token":"46MXFZVHWFNF","mac":"AA:BB:CC:99:99:99"}'
```

**Un jeton inventé.** Douze caractères au hasard.

**Un jeton périmé.** Frappez-en un d'une minute, attendez, essayez :

```bash
sudo mint-token -n 1 -m 1
```

Consignez les trois réponses dans un tableau — c'est le livrable de l'étape :

| Cas | Réponse HTTP | Message |
|---|---|---|
| Rejeu | | |
| Jeton inconnu | | |
| Jeton expiré | | |

## Questions

1. Un étudiant lit par-dessus votre épaule le jeton affiché sur votre écran, et
   l'utilise avant vous. Que se passe-t-il, pour lui et pour vous ?

2. Le même étudiant photographie le tag NFC d'un device **déjà** enrôlé. Que
   peut-il en faire ?

3. Le service écoute en HTTP, sans TLS. Quel est précisément le risque, sur ce
   réseau-là ? Qu'est-ce qui changerait en production ?

4. Pourquoi l'identifiant est-il dérivé de l'adresse MAC plutôt que tiré au
   hasard ? Citez un avantage et un inconvénient.

5. Le service est joignable par n'importe qui sur le réseau de l'îlot, sans
   authentification. Est-ce une faille ? Justifiez.
