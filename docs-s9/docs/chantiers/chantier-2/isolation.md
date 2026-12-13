---
id: isolation
title: 4. Ce que le device n'a pas le droit de faire
sidebar_position: 6
---

# Ce que le device n'a pas le droit de faire

**30 minutes.** Votre device a des identifiants valides. Ça ne veut pas dire
qu'il peut tout.

## Deux notions, deux échecs distincts

**L'authentification** répond à « qui es-tu ». **L'autorisation** répond à
« as-tu le droit de faire ça ». Les confondre est l'erreur la plus courante,
et les voir échouer séparément est le meilleur remède.

Regardez le journal du broker au moment où votre carte s'est connectée :

```bash
sudo tail -40 /var/log/mosquitto/mosquitto.log
```

```text
New client connected ... (p2, c1, k60, u'dev-038d3c').
Sending CONNACK to ... (0, 0)
```

`CONNACK (0, 0)` : connexion **acceptée**. L'authentification a réussi. Rien
n'est encore dit sur ce que ce client peut publier.

:::warning[Le broker n'écrit pas dans journalctl]
La configuration Debian de mosquitto redirige ses journaux vers
`/var/log/mosquitto/mosquitto.log`. Chercher avec `journalctl -u mosquitto` ne
donne que les messages de démarrage de l'unité, et laisse croire qu'il ne se
passe rien.

Deux brokers dans votre îlot, deux endroits où regarder : un fichier sur la
passerelle, la sortie standard du conteneur sur votre poste.
:::

## Lire l'ACL

```bash
sudo cat /etc/mosquitto/devices.acl
```

Vous y trouvez une strophe par device :

```
user dev-038d3c
topic write tel/dev-038d3c/#
topic write evt/dev-038d3c/#
topic write st/dev-038d3c
topic read  cmd/dev-038d3c/#
```

Lisez-la à voix haute : ce device ne peut écrire que sous son propre
identifiant, et ne reçoit que ses propres commandes. Il ne peut pas lire la
télémétrie de ses voisins, ni leur envoyer d'ordre.

## L'usurpation, et pourquoi personne ne la voit

Tentez de publier sous l'identité d'un autre, **avec vos identifiants
parfaitement valides** :

```bash
mosquitto_pub -h localhost -u dev-038d3c -P '<mot_de_passe>' \
  -t tel/dev-000000/temperature -m '{"value":99.9}'
```

Observez bien : **aucune erreur**. La commande rend la main normalement. Et
rien n'arrive sur votre poste.

MQTT n'a aucun mécanisme pour signaler à un publieur que son message a été
jeté. Le protocole ne le prévoit pas. Un device mal configuré peut émettre dans
le vide pendant des semaines sans que personne ne s'en aperçoive.

La seule trace est côté broker :

```bash
sudo grep -a -i denied /var/log/mosquitto/mosquitto.log | tail -5
```

```text
Denied PUBLISH from auto-... (d0, q0, r0, m0, 'tel/dev-000000/temperature', ...)
```

:::tip[Vérification]
Vous avez une ligne `Denied PUBLISH`. C'est le troisième livrable.
:::

:::danger[Et ce n'est visible que parce qu'on l'a demandé]
Mosquitto journalise les refus d'ACL au niveau `debug` uniquement, et la
configuration par défaut s'arrête à `information`. Sans la ligne
`log_type all` que pose l'installeur, le message serait jeté **deux fois** :
par l'ACL, puis par le filtre de journalisation.

Invisible côté client, invisible côté serveur. Retenez-le : un système
silencieux n'est pas un système qui fonctionne, c'est un système dont on ne
sait rien.
:::

## Questions

1. Un device compromis sur votre îlot ne peut pas usurper ses voisins.
   Qu'est-ce qu'il peut encore faire de nuisible ?

2. Comment détecteriez-vous, depuis la supervision, qu'un device tente
   d'usurper une identité ? Quelle donnée faudrait-il collecter, et où ?

3. Le compte `bridge` porte `topic readwrite #`. Pourquoi, et qu'est-ce que
   ça implique si la passerelle est compromise ?

4. Vous constatez qu'un device ne remonte plus rien depuis trois jours. Citez
   quatre causes possibles et, pour chacune, où vous iriez regarder en
   premier.

5. Quelle règle ajouteriez-vous à l'ACL pour qu'un device puisse publier un
   message de diagnostic lisible par tous les autres ? Est-ce souhaitable ?
