---
id: objectifs
title: Objectifs et livrables
sidebar_position: 1
---

# Chantier 3 — Superviser une flotte

**Durée : 3 heures.** À l'issue, vous savez répondre à « est-ce que la flotte
va bien ? » autrement que par une impression, et vous savez quel délai sépare
une panne de la personne qui l'apprend.

## La vraie question

Vos devices publient. Vous avez un tableau de bord. Tout est vert.

Comment savez-vous que c'est vrai ?

Un objet connecté ne tombe presque jamais en panne bruyamment. Il se tait. Et
un système de supervision naïf ne distingue pas « tout va bien » de « je ne
reçois plus rien » : dans les deux cas, il n'a rien d'alarmant à afficher.

**Le problème de l'observabilité est celui-ci :** comment construire une vue
qui dit la vérité sur ce qu'on n'observe pas — et comment faire en sorte que
quelqu'un l'apprenne sans avoir à regarder l'écran ?

## Ce qui vous attend

Vous héritez d'un tableau de bord qui fonctionne. Vous ne partirez pas d'une
page blanche : c'est volontaire, et c'est la situation normale en
exploitation. On reprend un système que quelqu'un d'autre a construit, on
apprend à le lire, puis on l'étend.

Vous allez d'abord remonter la chaîne de bout en bout, pour savoir où chercher
le jour où elle casse. Puis vous découvrirez que l'indicateur de présence le
plus évident — le topic d'état, avec son *Last Will* du chantier 1 — **ment**.
Vous en construirez un autre.

Ensuite seulement, vous écrirez une alerte, vous la ferez sonner pour de vrai,
et vous mesurerez les trois délais qui la séparent de l'événement.

## Compétences visées

- Localiser une rupture dans une chaîne MQTT → collecteur → base → affichage
- Distinguer une métrique métier d'une métrique d'exploitation
- Construire un indicateur de présence qui résiste aux modes de panne réels
- Écrire une règle d'alerte, et la valider sans débrancher de matériel
- Mesurer un délai de détection plutôt que l'estimer
- Nommer ce qu'une supervision ne couvre pas

## Livrables

| Livrable | Forme | Quand |
|---|---|---|
| Les quatre étages de la chaîne, une commande chacun | tableau | en séance |
| La preuve que le topic d'état ment | deux captures | en séance |
| Deux panneaux ajoutés au tableau de bord | capture | en séance |
| Une alerte qui sonne, avec le nom du device | capture + journal | en séance |
| Vos trois délais mesurés | tableau | en séance |
| Ce que votre supervision ne voit pas | 10 lignes | fin de séance |

## Déroulé

1. [Remonter la chaîne](./chaine) — 30 min
2. [Qui est vivant ?](./presence) — 40 min
3. [Étendre le tableau de bord](./panneaux) — 35 min
4. [Écrire une alerte, et la faire sonner](./alerte) — 50 min
5. [Ce qui ne doit pas sonner](./bruit) — 25 min

:::info[Prérequis]
Votre device doit être enrôlé et publier sa télémétrie — c'est l'acquis du
[chantier 2](../chantier-2/objectifs). Si vous l'avez révoqué à la fin du
chantier 2, réenrôlez-le avant de commencer.
:::

:::warning[Lancez la pile depuis le dépôt]
Votre pile Docker doit tourner depuis le dossier du dépôt cloné, et non
depuis une copie que vous auriez placée ailleurs. Le tableau de bord de ce
chantier arrive par `git pull` : une copie ne le recevra jamais, et vous
chercherez longtemps pourquoi votre écran ne ressemble pas à celui du voisin.

Voir [chantier 0 — Lancer la pile](../chantier-0/supervision).
:::
