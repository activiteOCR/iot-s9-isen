---
id: bruit
title: 5. Ce qui ne doit pas sonner
sidebar_position: 7
---

# Ce qui ne doit pas sonner

**25 minutes.** Une alerte que personne ne lit ne protège de rien. Savoir
quoi ne pas surveiller est la compétence la plus rare du métier.

## L'alerte qui s'use

Le premier réflexe, après avoir réussi une alerte, est d'en écrire dix
autres. C'est le réflexe qui détruit les astreintes.

Un canal d'alerte a une capacité d'attention finie, et elle n'appartient pas
à la machine : elle appartient à la personne de garde. Au-delà de quelques
notifications par semaine, elle commence à les parcourir. Au-delà de
quelques-unes par jour, elle les ignore — et le jour où une vraie panne
arrive, elle est enterrée sous les fausses.

Le test, avant d'écrire une règle : **qu'est-ce que je veux que quelqu'un
fasse, à deux heures du matin, en recevant ceci ?** Si la réponse est
« regarder, puis se rendormir », l'alerte ne doit pas exister. Elle sera un
panneau sur un tableau de bord, et c'est très bien.

## Le trou de votre supervision

Votre règle alerte sur les devices qui se taisent. Posez-vous la question
suivante, qui n'est pas un piège :

Trois devices sur votre îlot. L'un meurt et reste mort **sept heures**. Les
deux autres publient normalement. Que fait votre alerte ?

:::danger[Rien]
La fenêtre de la requête est de six heures. Au bout de six heures de silence,
le device mort n'a plus aucun point dans la fenêtre : il **disparaît du
résultat**. Il n'y a plus de série à comparer au seuil.

Les deux autres devices répondent, donc la requête renvoie bien des données
et l'état *No Data* ne se déclenche pas non plus.

Votre device est mort depuis sept heures et votre supervision est verte.
:::

Allonger la fenêtre repousse le problème sans le résoudre : il existera un
silence assez long pour en sortir.

Le défaut est plus profond que le réglage. Votre requête ne connaît que les
devices **qui ont parlé**. Alerter sur une absence suppose de savoir **qui
l'on attend** — c'est-à-dire de tenir une liste des devices qui devraient
être là, et de comparer.

Cette liste existe déjà sur votre îlot. Vous l'avez construite au chantier 2
sans le savoir : c'est le fichier d'ACL de la passerelle, qui contient une
strophe par device enrôlé.

Rapprocher les deux dépasse le temps de cette séance. Mais sachez que c'est
là que se trouve la vraie réponse, et que la plupart des supervisions
d'objets connectés en production ne l'ont pas.

## Le réglage qui fait croire au silence

Dans les options de votre règle, `Alert state if no data` est sur `No Data`.

Il serait raisonnable de penser que ce choix revient à ne rien faire. C'est
faux : Grafana bascule la règle dans un état dédié et émet une alerte
distincte, nommée `DatasourceNoData`, qui part elle aussi vers votre point de
contact.

Le choix qui rend vraiment muet est `Normal`. Ne le prenez jamais par
confort.

Garder le défaut est préférable, pour une raison de diagnostic : il sépare
deux pannes qui n'ont rien à voir. « Un device s'est tu » envoie quelqu'un
vers un objet. « La requête n'a rien renvoyé du tout » envoie quelqu'un vers
InfluxDB ou Telegraf. Confondre les deux fait perdre une heure.

:::info[Pour aller plus loin]
Une supervision doit alerter sur sa propre panne. Si Telegraf s'arrête, plus
aucune donnée n'entre, toutes vos règles se taisent ou passent en *No Data*,
et vos tableaux de bord restent figés sur leur dernière image — verte.

Quelle règle écririez-vous pour détecter ce cas précis ? Et où devrait-elle
tourner pour être crédible ?
:::

## Le livrable de fin de séance

Dix lignes, et c'est le livrable qui compte le plus de la journée :

- **ce que votre supervision ne voit pas** — citez trois pannes réelles qui
  passeraient inaperçues avec ce que vous avez construit aujourd'hui ;
- pour chacune, ce qu'il faudrait ajouter ;
- et votre avis sur ce qui vaut la peine d'être ajouté, pour une flotte de
  dix mille objets exploitée par deux personnes.

La dernière partie n'a pas de bonne réponse. Elle a des réponses défendables,
et c'est ce qu'on vous demande.

## Questions

1. Vous surveillez le RSSI et vous voulez être prévenu quand un device
   décroche. Un seuil fixe à −80 dBm produit des alertes à chaque fois que
   quelqu'un passe devant l'antenne. Proposez une formulation qui ne sonne
   que sur une dégradation durable.

2. Une alerte « température hors plage » est-elle une alerte d'exploitation
   ou une alerte métier ? Qui doit la recevoir, et est-ce la même personne
   que pour « device muet » ?

3. Les îlots de la salle partagent une base. Comment feriez-vous pour qu'une panne
   générale — la salle entière qui perd le réseau — produise **une**
   notification et non quinze ?
