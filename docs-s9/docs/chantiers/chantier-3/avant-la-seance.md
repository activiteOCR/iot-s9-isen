---
id: avant-la-seance
title: Avant la séance
sidebar_position: 2
---

# Avant la séance

Dix minutes chez vous. Elles évitent d'en perdre quarante en salle.

## 1. Mettre le dépôt à jour

Le tableau de bord de ce chantier est livré par le dépôt. Depuis votre clone :

```bash
git pull
```

Puis, depuis `ilot-s9/ilot-s9-laptop` :

```bash
docker compose up -d
docker compose ps
```

Les quatre conteneurs en `running`.

:::warning[Si vous aviez recopié le dossier ailleurs]
Vérifiez d'où tourne votre pile :

```bash
docker compose ls
```

La colonne `CONFIG FILES` doit pointer dans votre clone du dépôt. Si elle
pointe ailleurs, arrêtez la pile depuis ce dossier-là (`docker compose down`,
qui ne touche pas aux volumes), puis relancez-la depuis le dépôt. Vos données
InfluxDB survivent au déménagement tant que le dossier porte le même nom.
:::

## 2. Vérifier que le tableau de bord est arrivé

`http://localhost:3000`, identifiants `admin` / `iot-s9`, puis *Dashboards*.

Un tableau de bord nommé **Flotte de l'îlot** doit s'y trouver, avec quatre
panneaux. Vous ne l'avez pas importé : il est provisionné, c'est-à-dire livré
comme un fichier et chargé au démarrage de Grafana.

Si les panneaux affichent `No data` mais sans triangle d'erreur rouge, c'est
normal : votre device ne publie pas encore. Avec un triangle rouge, la
requête échoue et il faut le signaler.

## 3. Avoir un device qui publie

Ce chantier observe une flotte. Il lui en faut une, même réduite à un objet.

Votre device du chantier 2 doit être enrôlé et en service. Si vous l'avez
révoqué à la dernière étape du chantier 2, réenrôlez-le : un jeton neuf, la
commande `oublier` dans la console du device, et le cycle recommence.

Vérification en une ligne, depuis `ilot-s9-laptop` :

```bash
docker compose exec mosquitto mosquitto_sub -t 'ilot+/tel/#' -v -W 10
```

Dix secondes, puis la main vous revient. Des lignes doivent défiler.

## 4. Lire, sans rien faire

Deux pages du chantier 1, à relire :

- [Le dernier mot](../chantier-1/last-will) — le *Last Will*, ce qu'il promet
  et comment il est publié.
- [Voir sa flotte](../chantier-1/flotte) — la convention de nommage des
  topics.

Vous allez passer la séance à démonter ce que vous y avez construit. Autant
s'en souvenir.

:::tip[Une question à se poser avant d'arriver]
Le *Last Will* est publié par le broker quand un client disparaît. Dans quels
cas le broker peut-il savoir qu'un client a disparu — et dans quels cas
pourrait-il ne pas le savoir, ou décider de ne rien dire ?

Notez votre réponse. On la confrontera à la mesure à l'étape 2.
:::
