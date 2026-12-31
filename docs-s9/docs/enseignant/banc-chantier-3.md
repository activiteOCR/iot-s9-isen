---
id: banc-chantier-3
title: Banc — Chantier 3 (mesures du 20/12)
sidebar_position: 10
---

# Banc chantier 3 — ce qui a été mesuré le 20 décembre 2026

Page de travail, pas de corrigé. Elle enregistre ce que le banc a montré
pendant la mise au point du chantier 3, avant que les pages étudiantes
n'existent. Tout ce qui suit a été observé sur l'îlot 3 : un ESP32-C6
`dev-038d3c`, une passerelle Raspberry Pi, Grafana 11.1 et InfluxDB 2.7 sur
le laptop.

:::warning[Statut]
Les chiffres de cette page sont des mesures, pas des spécifications. Ils
dépendent des versions installées et des réglages par défaut de Grafana 11.1.
À revérifier si la pile change de version.
:::

## La présence ne se lit pas sur le topic d'état

C'est la découverte qui structure le chantier.

Le 20 décembre à 16h05, le broker a coupé la session d'un device dont les
identifiants venaient d'être révoqués. La série `etat`, alimentée par le topic
`st/<id>` et son Last Will, **n'a enregistré aucun `offline`**. Elle a continué
d'afficher `online` pendant les huit minutes où le device était effectivement
coupé.

Relevé brut de la série `etat` ce jour-là :

```
15:52:46  offline
15:52:46  online
16:00:02  offline      <- saut d'horloge, keepalive expire d'un coup
16:00:17  online
16:13:05  online
```

Rien à 16h05.

Hypothèse, non vérifiée à ce jour : mosquitto ne publie pas le Last Will
lorsqu'il ferme lui-même une session pour identifiants invalides, alors qu'il
le publie bien sur une expiration de keepalive — le `offline` de 16:00:02 en
témoigne. À confirmer en lisant le code ou en rejouant le cas.

**Conséquence de conception, adoptée :** la présence se déduit de l'absence de
télémétrie récente, jamais du topic d'état. C'est ce que fait le panneau
« État de la flotte », et c'est ce que fait la règle d'alerte.

## Chaîne de notification

Le point de contact vise nginx sur la passerelle, port 8080, `location /alerte`
qui renvoie 204. Aucun conteneur supplémentaire, et la notification voyage du
laptop **vers** la passerelle — l'inverse de la télémétrie.

Vérifié le 20/12 : le conteneur Grafana joint `10.10.3.1:8080` sans réglage
particulier (Docker Desktop route les réseaux de l'hôte).

## Les trois délais, mesurés

Câble retiré à 17h56 sur un device publiant toutes les 5 s, seuil à 60 s,
intervalle d'évaluation 1 min, *pending period* 0 s.

| Instant | Événement |
| --- | --- |
| 17:56:00 | câble retiré |
| 17:57:50 | instance d'alerte créée (le silence a dépassé 60 s) |
| 17:58:27 | `POST /alerte` — première notification |
| 18:00:50 | carte rebranchée, règle repassée en `Normal` |
| 18:03:27 | `POST /alerte` — notification de résolution |

Trois nombres en sortent :

- **2 min 27 s** entre l'événement physique et la notification. C'est le délai
  de détection à annoncer à un client, et il se règle avec trois boutons :
  le seuil, l'intervalle d'évaluation, la *pending period*.
- **`group_wait` ≈ 30 s** : 17:57:50 → 17:58:27.
- **`group_interval` = 5 min**, compté **depuis l'envoi précédent** et non
  depuis le changement d'état : 17:58:27 → 18:03:27.

Ce dernier point est contre-intuitif et mérite d'être découvert plutôt
qu'énoncé. La panne était finie à 18:00:50, l'astreinte ne l'a su qu'à
18:03:27 : deux minutes trente-sept pendant lesquelles quelqu'un se déplace
peut-être pour un problème déjà résolu. Et ce retard ne dépend pas de la
panne — il dépend de l'heure à laquelle la première alerte est partie.

Grafana notifie donc bien les résolutions. C'est à savoir avant de brancher ce
webhook sur un canal que quelqu'un lit vraiment.

## La règle, telle qu'elle fonctionne

Exportée depuis l'interface après validation. Elle n'est **pas** provisionnée :
les ressources d'alerte livrées par fichier sont en lecture seule dans
l'interface, et écrire cette règle est l'exercice. Ceci est la réponse de
référence.

```yaml
apiVersion: 1
groups:
  - orgId: 1
    name: 1m
    folder: Ilot
    interval: 1m
    rules:
      - uid: ilot-device-muet
        title: Device muet
        condition: C
        data:
          - refId: A
            relativeTimeRange: { from: 600, to: 0 }
            datasourceUid: influx-ilot
            model:
              refId: A
              query: |
                from(bucket: "iot")
                  |> range(start: -6h)
                  |> filter(fn: (r) => r._measurement == "telemetrie")
                  |> group(columns: ["ilot", "device"])
                  |> last()
                  |> map(fn: (r) => ({ r with _value: (float(v: int(v: now())) - float(v: int(v: r._time))) / 1000000000.0 }))
                  |> keep(columns: ["_time", "ilot", "device", "_value"])
          - refId: B
            datasourceUid: __expr__
            model: { refId: B, type: reduce, expression: A, reducer: last }
          - refId: C
            datasourceUid: __expr__
            model:
              refId: C
              type: threshold
              expression: B
              conditions:
                - evaluator: { type: gt, params: [60] }
        noDataState: NoData
        execErrState: Error
        for: 0s
```

`datasourceUid: influx-ilot` est l'uid figé dans
`provisioning/datasources/influx.yml`. Sans lui, la règle ne serait pas
transposable d'un îlot à l'autre.

## Deux pièges rencontrés en la construisant

### `keep` sans `_time` efface les étiquettes

Première version de la dernière ligne :

```
|> keep(columns: ["ilot", "device", "_value"])
```

La règle fonctionnait et sonnait correctement, mais l'instance d'alerte ne
portait que `alertname` et `grafana_folder`. **L'alerte ne disait pas quel
device s'était tu.** Avec un objet sur le banc on ne le remarque pas ; avec
quinze objets en salle, la notification devient inutilisable.

Garder `_time` suffit : Grafana reconnaît alors une série temporelle et
conserve ses étiquettes, qui traversent ensuite Reduce et Threshold intactes.

À faire découvrir avec le bouton **Preview** de l'éditeur de règle, qui montre
les étiquettes à chaque étape sans rien enregistrer ni débrancher.

### La fenêtre de requête doit survivre à la panne

La fenêtre est à six heures, et ce n'est pas un hasard. Réduite à deux
minutes, un device muet depuis trois minutes sort du résultat : plus de série,
donc plus rien à comparer au seuil. Le capteur est mort et la supervision
affiche `OK`.

## Le trou qui reste

Ni la fenêtre, ni le réglage *no data* ne bouchent le cas suivant : trois
devices sur l'îlot, un seul mort depuis sept heures. Les deux autres
répondent, la requête renvoie donc des données et il n'y a pas d'état
*No Data* ; le mort, lui, est sorti de la fenêtre. Personne n'est alerté.

Alerter sur l'absence suppose de savoir **qui l'on attend**. Notre requête ne
connaît que ceux qui ont parlé. Il faudrait une liste des devices attendus —
ce que le provisioning produit déjà côté passerelle, dans `devices.acl`.

Hors périmètre de trois heures de TP. Excellente question de soutenance.

## À propos du réglage *no data*

Contrairement à ce qu'on pourrait croire, `No Data` ne veut pas dire « ne rien
faire ». Grafana bascule la règle dans un état dédié et émet une alerte
distincte nommée `DatasourceNoData`, qui part elle aussi vers le point de
contact. Le choix qui rend muet, c'est `Normal`.

Laisser le défaut est préférable : il sépare deux pannes qui ne se
diagnostiquent pas de la même façon — « un device s'est tu » et « la requête
n'a rien renvoyé du tout », c'est-à-dire InfluxDB ou Telegraf tombé.

## Captures à récupérer pour les pages étudiantes

- La dent de scie de l'uptime au rebranchement de 18h00 : chute verticale de
  1,67 h à zéro. Première signature de redémarrage obtenue sur ce banc.
- Le RSSI du 20/12 à 16h55 : marche nette de −40 à −50 dBm, sans décrochage
  de l'uptime sur la même minute. Deux panneaux qui se recoupent pour
  distinguer un changement radio d'une reconnexion — c'est le raisonnement
  qu'on veut enseigner, et il est arrivé tout seul.
