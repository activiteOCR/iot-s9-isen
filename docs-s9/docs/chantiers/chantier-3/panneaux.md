---
id: panneaux
title: 3. Étendre le tableau de bord
sidebar_position: 5
---

# Étendre le tableau de bord

**35 minutes.** Hériter d'un système et l'améliorer, plutôt que de le
reconstruire.

## Lire avant d'écrire

Ouvrez **Flotte de l'îlot** et survolez le petit `i` dans l'en-tête de chaque
panneau : ils portent chacun une description qui explique pourquoi il est là.
Lisez les quatre.

Puis ouvrez le panneau **Uptime** en édition (`e` au survol) et regardez sa
requête. Trois lignes, et une habitude à prendre :

```
|> group(columns: ["device"])
|> aggregateWindow(every: v.windowPeriod, fn: last, createEmpty: false)
|> drop(columns: ["_start", "_stop"])
```

`v.windowPeriod` est une variable fournie par Grafana : elle vaut la largeur
d'un pixel de votre graphique. Agréger à cette résolution, c'est demander à
InfluxDB exactement ce que l'écran peut montrer, et pas un point de plus.
Sur six heures de données à cinq secondes, la différence se compte en
secondes de chargement.

Le `drop` retire les bornes de fenêtre qu'`aggregateWindow` ajoute, et sans
lequel la légende afficherait un pavé illisible à la place du nom du device.

## Le panneau le plus sous-estimé

Regardez l'uptime sur plusieurs heures. Une droite qui monte, c'est un objet
qui tourne. Une **dent de scie** — une chute verticale à zéro — c'est un
redémarrage.

Rien d'autre ne vous le dira. Un device qui reboote toutes les heures publie
sa télémétrie normalement entre deux redémarrages, répond au *ping*, et
n'alerte sur rien. Il est simplement en train de mourir.

:::tip[Cherchez-en une]
Débranchez et rebranchez votre device, puis revenez sur ce panneau. La chute
est nette. Gardez la capture : c'est la signature que vous reconnaîtrez au
chantier 5.
:::

## Deux panneaux à ajouter

À vous. Reprenez la liste des métriques relevée à l'étape 1 — celles que vos
devices publient réellement — et ajoutez **deux** panneaux au tableau de bord.

Choisissez-les en vous posant une seule question : *quelle décision ce
panneau me permet-il de prendre ?* Un graphique qu'on regarde sans jamais
agir dessus est un graphique à supprimer.

Quelques pistes, si rien ne vient :

- **Un décompte de devices vus récemment.** Un seul chiffre, en gros. C'est
  souvent le panneau le plus consulté d'un tableau de bord de flotte, et le
  plus simple à écrire.
- **Le RSSI minimum de la flotte.** Pas la moyenne : la moyenne d'une flotte
  cache précisément l'objet qui va décrocher.
- **Une métrique métier** — humidité, ou ce que publie votre firmware — pour
  avoir sous les yeux la différence entre une donnée d'exploitation et une
  donnée de production.

:::info[Pour aller plus loin]
Grafana sait afficher des *annotations* : des marques verticales sur les
graphiques, posées à un instant donné. Faire apparaître les redémarrages de
device en annotation sur tous les panneaux à la fois change complètement la
lecture d'un incident.
:::

## Ce que vous pouvez casser, et ce qui revient

Le tableau de bord est **provisionné** : il est livré par un fichier du
dépôt, chargé au démarrage de Grafana. Vos modifications sont néanmoins
autorisées et conservées — l'option `allowUiUpdates` est activée pour cette
raison précise.

Conséquence utile : vous pouvez tout casser. Si vous voulez revenir à la
version d'origine, supprimez le tableau de bord dans Grafana ; il sera
rechargé depuis le fichier dans les trente secondes.

Conséquence moins utile, et qui vaut d'être connue : vos ajouts vivent dans
la base de Grafana, pas dans le dépôt. Ils ne survivront pas à un
`docker compose down -v`, et votre voisin ne les verra jamais. Pour qu'un
panneau devienne commun à tout le monde, il faut qu'il passe par le fichier —
c'est-à-dire par une relecture et un commit, comme du code.

C'est la différence entre bricoler un écran et livrer un outil.

## Le livrable

Une capture du tableau de bord avec vos deux panneaux, et pour chacun **une
phrase** : quelle décision il permet de prendre.

Si vous n'arrivez pas à écrire la phrase, le panneau n'a rien à faire là.

## Questions

1. `v.windowPeriod` adapte la résolution à la largeur de l'écran. Que se
   passe-t-il si vous le remplacez par `5s` en dur, et que quelqu'un affiche
   une semaine de données ?

2. Vous avez choisi `last` pour agréger l'uptime et `mean` pour la
   température. Qu'obtiendriez-vous avec `mean` sur l'uptime, et pourquoi la
   dent de scie deviendrait-elle difficile à voir ?

3. Un tableau de bord de flotte doit-il montrer les objets qui vont bien ?
   Argumentez dans les deux sens, puis tranchez pour une flotte de dix mille
   devices.
