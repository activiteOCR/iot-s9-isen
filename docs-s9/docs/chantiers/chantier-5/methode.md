---
id: methode
title: 1. Tenir un incident
sidebar_position: 3
---

# Tenir un incident

**20 minutes, avant que quoi que ce soit n'arrive.** Lisez cette page
maintenant. Vous n'aurez pas le calme de la lire plus tard.

## Ce qui rate, en général

Ce n'est presque jamais la compétence technique. C'est la conduite.

Une équipe qui perd un incident fait toujours les mêmes choses : trois
personnes tapent sur trois claviers en même temps, personne ne note l'heure,
on change deux paramètres d'un coup, et au bout de quarante minutes plus
personne ne sait dans quel état est le système ni ce qui a déjà été essayé.
Le service finit par revenir, sans qu'on sache lequel des huit gestes l'a
rétabli.

Les quatre règles ci-dessous existent contre ça.

## Une seule main sur le clavier

Le pilote agit, les autres lisent. Ça paraît lent et c'est l'inverse : à deux
claviers, vous ne saurez jamais lequel de vos deux gestes a produit l'effet
que vous observez.

Le pilote **annonce avant d'agir** : « je redémarre le broker de la
passerelle ». Le scribe note. Puis il agit.

## Noter l'heure, toujours

Chaque ligne de la chronologie porte une heure. Pas « ensuite », pas « un peu
après » : `17:43`.

```text
17:38  constat : plus de points sur le panneau temperature depuis 17:12
17:40  mosquitto_sub sur la passerelle : dev-xxx publie toujours
17:43  pilote redemarre telegraf (aucun effet)
17:45  verificateur : les evenements passent, pas la telemetrie
```

Deux raisons. La première est que votre post-mortem en dépend entièrement.
La seconde est plus immédiate : une chronologie écrite vous empêche de
réessayer trois fois la même chose en croyant que c'est nouveau.

:::warning[L'heure de qui ?]
Votre poste et votre passerelle n'ont pas forcément la même heure. La
passerelle n'a pas d'horloge sauvegardée.

Vérifiez-le maintenant, pas pendant l'incident, et notez l'écart s'il y en a
un. Sans ça, vous comparerez des journaux qui ne parlent pas du même instant,
et vous construirez une chronologie fausse en croyant la mesurer.
:::

## Un changement à la fois, et on observe

Modifiez une chose. Regardez ce que ça fait. Puis décidez de la suivante.

Si un changement n'a rien donné, **remettez-le comme avant** avant d'essayer
autre chose. Sinon vous accumulez des modifications dont vous ne connaissez
plus la liste, et votre îlot finit dans un état que personne n'a jamais
testé — y compris celui qui l'a conçu.

## Séparer ce qu'on voit de ce qu'on croit

C'est le rôle du vérificateur, et c'est la différence entre une équipe qui
trouve et une équipe qui tourne en rond.

| On observe | On suppose |
|---|---|
| Le panneau n'affiche plus de points depuis 17:12 | Le device est tombé |
| `mosquitto_sub` ne renvoie rien sur le laptop | Le réseau est coupé |
| Le device n'apparaît plus dans la base | Le device ne publie plus |

La colonne de droite est toujours plausible et souvent fausse. Chaque fois
que quelqu'un énonce une supposition, la bonne question est : **quelle
commande la confirmerait ?** Et on la lance.

Un fait sans commande à l'appui n'est pas un fait.

## Les trois « causes » à ne pas confondre

Le vocabulaire compte, parce que la soutenance portera dessus.

**Le symptôme** est ce que l'utilisateur voit : « les courbes sont figées ».

**La cause immédiate** est le maillon qui ne fait pas son travail : « le
broker refuse les publications de ce device ».

**La cause racine** est ce qui a mis le système dans cet état, et surtout ce
qui a permis que ça arrive : « une modification de configuration appliquée
sans vérification, et aucune alerte ne couvrait ce cas ».

On s'arrête presque toujours trop tôt. Réparer la cause immédiate rétablit le
service ; seule la cause racine empêche la récidive. Un post-mortem qui
conclut sur la cause immédiate n'a pas fini son travail.

## Et maintenant

Rien ne va se passer pendant un moment. Profitez-en : relevez l'état normal
de votre îlot, celui que vous êtes censés avoir noté avant la séance.

Combien de devices publient. À quelle cadence. Quel silence affiche la table
de votre tableau de bord. Depuis quand ils tournent.

Si ce relevé n'existe pas, vous ne saurez pas reconnaître l'anormal.
