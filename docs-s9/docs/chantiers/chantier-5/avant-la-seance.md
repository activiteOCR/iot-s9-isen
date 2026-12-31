---
id: avant-la-seance
title: Avant la séance
sidebar_position: 2
---

# Avant la séance

Peu de choses, et surtout rien à installer. Mais ces quelques minutes
décident de votre séance.

## 1. Vérifier que votre îlot est en bon état

Tous vos devices enrôlés, publiant, visibles sur le tableau de bord. Votre
alerte du chantier 3 en état `Normal` et non en erreur.

```bash
docker compose ps
```

Si quelque chose est déjà cassé en arrivant, dites-le avant qu'on commence.
Une panne qui traînait depuis la séance précédente et qu'on prendrait pour
celle du jour gâcherait l'exercice pour tout le monde — et d'abord pour vous.

## 2. Relire vos propres notes

Pas le cours : **vos notes**.

Ressortez vos livrables des chantiers 2 et 3. Le tableau des quatre étages de
la chaîne avec sa colonne « si ça ne répond rien ». Les mesures de délai. La
liste de ce que votre supervision ne voit pas.

Ce dernier document est le plus utile de tous aujourd'hui. Vous y avez écrit
vous-mêmes les angles morts de votre système. Il y a une chance réelle que la
panne du jour s'y trouve déjà.

## 3. Préparer de quoi écrire

Le scribe a besoin d'un document ouvert avant que ça commence, pas après.
N'importe quoi fait l'affaire — un fichier texte, un carnet — à condition
qu'il soit prêt et que l'heure y figure à chaque ligne.

:::tip[Une ligne qui vaut cher]
Avant de commencer, notez l'état normal de votre îlot : combien de devices
publient, à quelle cadence, quel RSSI, depuis quand ils tournent.

Une chronologie d'incident commence toujours par « voici à quoi ça
ressemblait quand tout allait bien ». Sans cette ligne, vous passerez la
séance à vous demander si ce que vous voyez est anormal.
:::

## 4. Ne rien préparer d'autre

Pas de script de diagnostic écrit à l'avance, pas de commandes recopiées dans
un fichier. Ce n'est pas interdit, c'est inutile : vous ne savez pas ce qui
va tomber, et une procédure préparée pour la mauvaise panne coûte plus de
temps qu'elle n'en fait gagner.

Ce qui sert, c'est de savoir où regarder. Vous le savez déjà.
