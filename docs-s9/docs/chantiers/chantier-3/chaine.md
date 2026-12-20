---
id: chaine
title: 1. Remonter la chaîne
sidebar_position: 3
---

# Remonter la chaîne

**30 minutes.** Avant de regarder un écran, savoir d'où vient ce qu'il
affiche.

## Quatre étages, quatre pannes différentes

Entre votre device et le graphique, la donnée traverse quatre services. Chacun
peut tomber, et chacun tombe d'une manière qui ne ressemble pas aux autres.

```text
device  ──MQTT──>  broker d'îlot  ──bridge──>  broker laptop
                                                     │
                                                 Telegraf
                                                     │
                                                 InfluxDB
                                                     │
                                                  Grafana
```

Un graphique vide ne vous dit pas lequel des quatre a lâché. Il faut
descendre.

## Une commande par étage

Exécutez les quatre, dans l'ordre, et notez ce que chacune répond. C'est
votre premier livrable — et surtout, c'est l'échelle de diagnostic que vous
redescendrez au chantier 5, sous pression, avec un incident en cours.

### Étage 1 — le device parle-t-il ?

Sur la passerelle :

```bash
mosquitto_sub -h localhost -u admin -P '<mdp_admin>' -t 'tel/#' -v -W 10
```

### Étage 2 — le bridge transporte-t-il ?

Sur le laptop, depuis `ilot-s9-laptop` :

```bash
docker compose exec mosquitto mosquitto_sub -t 'ilot+/tel/#' -v -W 10
```

Notez le préfixe : les topics arrivent sous `ilotN/`. C'est le bridge qui
l'ajoute, et c'est ce qui permettra plus tard de distinguer cinq îlots dans
une seule base.

### Étage 3 — le collecteur écrit-il ?

```bash
docker compose logs --since 5m telegraf
```

Telegraf est bavard quand il échoue et silencieux quand tout va bien. Pas de
nouvelle, bonne nouvelle — ce qui est, soit dit en passant, une propriété
agaçante.

### Étage 4 — la base contient-elle quelque chose ?

Dans Grafana, *Explore*, source `InfluxDB` :

```
from(bucket: "iot")
  |> range(start: -10m)
  |> filter(fn: (r) => r._measurement == "telemetrie")
  |> count()
```

## Ce que la base contient vraiment

Toujours dans *Explore*, deux requêtes pour faire l'inventaire plutôt que de
le supposer.

Les mesures disponibles :

```
import "influxdata/influxdb/schema"
schema.measurements(bucket: "iot")
```

Les métriques publiées par vos devices :

```
import "influxdata/influxdb/schema"
schema.tagValues(bucket: "iot", tag: "metrique")
```

:::tip[À relever]
La liste exacte des métriques. Vous en aurez besoin à l'étape 3, et il est
plus sûr de la lire que de deviner ce que le firmware publie.
:::

## Pourquoi `telemetrie` et pas `temperature`

Vous avez peut-être remarqué que la température n'est pas une mesure à elle
seule : elle est une **valeur étiquetée** `metrique=temperature` à l'intérieur
de la mesure `telemetrie`.

Ce choix est celui de Telegraf, et il vient directement de la convention de
topics du chantier 1. Regardez `telegraf/telegraf.conf` :

```toml
topics = ["+/tel/+/+"]
tags = "ilot/_/device/metrique"
```

Chaque niveau du topic devient une étiquette. Ajouter une métrique au firmware
ne demande donc aucune modification de la chaîne : elle apparaît toute seule
dans la base, avec son étiquette.

C'est une propriété qu'on obtient en nommant ses topics avant d'écrire du
code, et qu'on ne rattrape pas après.

## Le livrable

Un tableau à quatre lignes : l'étage, la commande, ce qu'elle a répondu, et
**ce que vous en concluriez si elle ne répondait rien**. Cette dernière
colonne est la seule qui compte.

## Questions

1. Le bridge préfixe les topics par `ilotN/`. Si deux îlots étaient
   configurés avec le même numéro, que verriez-vous dans Grafana ? La panne
   serait-elle visible, ou silencieuse ?

2. Telegraf ne dit rien quand tout va bien. Proposez un moyen de distinguer
   « Telegraf travaille » de « Telegraf est mort » sans lire ses journaux.

3. L'étage 1 répond et l'étage 2 ne répond pas. Citez trois causes possibles,
   et pour chacune, la commande qui la confirmerait ou l'écarterait.
