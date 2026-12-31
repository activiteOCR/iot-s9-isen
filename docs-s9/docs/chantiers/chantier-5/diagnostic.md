---
id: diagnostic
title: 2. Chercher
sidebar_position: 4
---

# Chercher

**60 minutes.** Vous avez déjà l'outil. Il s'appelle l'échelle de diagnostic
et vous l'avez construite au chantier 3.

## Redescendre la chaîne

Quatre étages, une commande chacun, et la réponse de chacun élimine ou
désigne une moitié du problème.

```text
device  ──MQTT──>  broker d'îlot  ──bridge──>  broker laptop
                                                     │
                                                 Telegraf
                                                     │
                                                 InfluxDB
                                                     │
                                                  Grafana
```

Votre livrable du chantier 3 contient le tableau avec les quatre commandes.
Sortez-le. C'est maintenant qu'il sert, et c'est pour ce moment précis qu'on
vous avait demandé la colonne « si ça ne répond rien ».

:::tip[Par où commencer]
Par le bas ou par le haut, peu importe — mais **par un bout**, pas par le
milieu au hasard.

Commencer par le bas, côté device, est souvent plus rapide : vous saurez tout
de suite si le problème est « l'objet ne parle plus » ou « l'objet parle et
on ne l'entend pas ». Ce sont deux enquêtes complètement différentes, et
elles ne mobilisent pas les mêmes personnes dans la vraie vie.
:::

## Qu'est-ce qui marche encore ?

Le réflexe est de regarder ce qui ne marche pas. Le renseignement est dans ce
qui marche.

Une panne qui coupe tout est facile à localiser et pauvre en information.
Une panne **partielle** vous dit beaucoup plus : le maillon en cause est
forcément celui qui peut distinguer ce qui passe de ce qui ne passe pas.

Posez-vous donc systématiquement :

- Tous les devices sont-ils touchés, ou seulement certains ?
- Tous les types de messages sont-ils touchés — télémétrie, événements, état,
  commandes ?
- Est-ce permanent, ou intermittent ?
- Depuis quand ? Et ça, votre base sait le dire à la seconde.

**Les trois premières questions localisent. La quatrième date.** Et une panne
datée est une panne dont on peut chercher la cause dans ce qui s'est passé à
ce moment-là.

## Dater avec vos propres données

C'est l'avantage d'avoir construit une supervision avant d'en avoir besoin.
Dans *Explore* :

```
from(bucket: "iot")
  |> range(start: -6h)
  |> filter(fn: (r) => r._measurement == "telemetrie")
  |> group(columns: ["device"])
  |> last()
```

Le dernier point de chaque device, à la seconde près. Comparez-les entre
eux : s'ils s'arrêtent tous au même instant, c'est un maillon commun. S'ils
s'arrêtent à des moments différents, ce n'en est pas un.

Cette seule requête vaut vingt minutes de discussion.

## Les journaux, et le niveau qui les rend bavards

Sur la passerelle :

```bash
sudo tail -n 100 /var/log/mosquitto/mosquitto.log
```

Rappels du chantier 2, parce qu'ils vous coûteront cher si vous les avez
oubliés : **mosquitto n'écrit pas dans `journalctl`** sur Debian, et `grep` a
besoin de `-a` parce que le fichier contient des octets binaires.

Et surtout : certains refus ne sont journalisés qu'en niveau `debug`. Si
votre passerelle est restée en niveau par défaut, il y a des choses que votre
journal ne vous dira pas — non parce qu'elles n'arrivent pas, mais parce que
personne ne les écrit.

:::warning[Changer le niveau de journalisation n'est pas rétroactif]
Passer en `debug` maintenant vous montrera ce qui se passe **à partir de
maintenant**. Ce qui s'est produit avant est perdu.

Notez-le dans votre chronologie : « à 17h52, nous avons activé le niveau
debug ; les événements antérieurs ne sont pas observables ». C'est une
limite de votre enquête, et un post-mortem honnête la mentionne.
:::

## Ce qu'il ne faut pas faire

**Redémarrer pour voir.** Un redémarrage est une action de réparation, pas de
diagnostic. Il peut masquer la panne sans l'expliquer, et vous aurez perdu
l'état dans lequel le système se trouvait.

**Changer plusieurs choses pour aller plus vite.** Vous n'irez pas plus vite,
vous saurez seulement moins de choses.

**Conclure sur la première explication plausible.** Elle est plausible, c'est
tout ce que vous en savez. Demandez-vous ce qui devrait être vrai si elle
l'était, et allez le vérifier.

## Quelques pannes réelles de cette infrastructure

Aucune n'est inventée : toutes ont eu lieu sur ce banc pendant sa mise au
point.

- Un poste qui ne recevait plus rien pendant que tout affichait `running`,
  parce qu'un antivirus avait reclassé le réseau en public.
- Une passerelle dont l'horloge était fausse de quatre mois, ce qui cassait
  silencieusement l'expiration des jetons.
- Un pont qui se reconnectait toutes les soixante et onze secondes et perdait
  deux ou trois mesures à chaque cycle.
- Une erreur de collecteur attribuée pendant des semaines au mauvais
  composant, faute d'avoir lu sa configuration avant de conclure.

Remarquez ce qu'elles ont en commun : dans aucun de ces cas le composant
fautif n'affichait d'erreur. Le système allait bien, de son point de vue.

## Ce qu'il faut avoir à la fin de cette étape

Pas forcément la réparation — mais :

- l'instant précis du début, établi par vos données ;
- le périmètre exact : qui est touché, qui ne l'est pas, quels messages ;
- le maillon en cause, désigné par une observation et non par élimination ;
- et la liste de ce que vous avez vérifié qui s'est révélé sain.

Cette dernière liste compte autant que le reste. En soutenance, « nous avons
écarté le réseau parce que les événements continuaient de passer » vaut
beaucoup plus que « c'était l'ACL ».
