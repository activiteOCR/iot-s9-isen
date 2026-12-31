---
id: objectifs
title: Objectifs et règles du jeu
sidebar_position: 1
---

# Chantier 5 — Gestion d'incident

**Durée : 3 heures.** Pendant cette séance, quelque chose va casser sur votre
îlot. On ne vous dira ni quoi, ni quand.

## Ce que c'est

Les cinq chantiers précédents vous ont appris à construire. Celui-ci vous
demande de vous en servir, dans les conditions où ça compte : sans énoncé,
sans savoir ce qu'on cherche, avec un système qui marchait il y a une heure.

C'est aussi votre sujet d'examen. **Le post-mortem que vous écrirez
aujourd'hui est le document que vous présenterez en soutenance.** Il n'y en
aura pas d'autre.

## La question du jour

Ce n'est pas « trouvez la panne ». Vous la trouverez — vous êtes trois, vous
avez trois heures et un système que vous connaissez.

C'est celle-ci : **comment l'avez-vous su ?**

Avez-vous été prévenus par ce que vous avez construit au chantier 3, ou
l'avez-vous découvert en passant devant un écran ? Ou bien a-t-il fallu qu'on
vous le dise ?

La réponse est déjà jouée. Elle dépend des seuils que vous avez choisis, de
l'alerte que vous avez écrite, du panneau que vous avez ajouté ou pas. Vous
ne pouvez plus rien y changer aujourd'hui, et c'est exactement la situation
d'une équipe d'exploitation le jour de l'incident.

## Compétences visées

- Tenir une chronologie d'incident pendant qu'on le subit
- Descendre une chaîne technique sans y toucher au hasard
- Distinguer un symptôme, une cause immédiate et une cause racine
- Rétablir un service sans détruire les preuves de ce qui s'est passé
- Écrire un post-mortem qui serve à quelqu'un d'autre que son auteur

## Règles du jeu

Elles ne sont pas négociables, et ce ne sont pas des brimades : chacune
supprime une échappatoire qui vous priverait de l'exercice.

:::danger[Interdit pendant toute la séance]
- **Réinstaller quoi que ce soit.** Pas de `setup-ilot.sh`, pas de
  réinstallation de la passerelle, pas de `docker compose down -v`.
- **Reflasher un device.** Ni v1, ni v2, ni rien.
- **Restaurer une sauvegarde** ou revenir à un état antérieur en bloc.

Tout le reste est permis : lire n'importe quel journal, interroger la base,
modifier une configuration — à condition de noter ce que vous modifiez.
:::

La raison est simple. Une remise à zéro fait disparaître la panne **et** son
explication. En exploitation, c'est la pire des issues : le service revient,
personne ne sait pourquoi il était tombé, et ça recommencera.

## Les rôles

Répartissez-vous ces rôles dès le début, et tenez-les.

**Le pilote** tient le clavier. Il est le seul à modifier quoi que ce soit, et
il annonce à voix haute ce qu'il fait avant de le faire.

**Le scribe** écrit la chronologie, en temps réel, avec des heures. Il ne
touche à rien. C'est le rôle qu'on croit ingrat et qui détermine la note,
parce que personne ne reconstitue une chronologie de mémoire trois heures
plus tard.

**Le vérificateur** cherche les preuves, relit les hypothèses du pilote et
pose les questions gênantes. C'est lui qui demande « comment tu le sais ? ».

Si vous n'êtes que deux, fusionnez pilote et vérificateur, jamais le scribe.

## Livrables

| Livrable | Forme | Quand |
|---|---|---|
| La chronologie brute | notes horodatées | en séance |
| Le post-mortem | gabarit rempli | fin de séance |
| La preuve du rétablissement | capture | fin de séance |

Le post-mortem est rendu en fin de séance. Il n'est pas retravaillé entre la
séance et la soutenance : ce que vous aurez écrit sous contrainte est ce que
vous présenterez.

## Déroulé

1. [Tenir un incident](./methode) — 20 min, avant que quoi que ce soit n'arrive
2. [Chercher](./diagnostic) — 60 min
3. [Réparer sans effacer les preuves](./reparer) — 25 min
4. [Le post-mortem](./post-mortem) — 60 min

:::info[Prérequis]
Tous les devices de votre îlot doivent être enrôlés et publier, et votre
tableau de bord du chantier 3 doit fonctionner avec l'alerte que vous y avez
écrite. Si votre alerte ne marche plus, ne la réparez pas aujourd'hui : notez
que vous démarrez sans elle, et vivez avec. Ça fera partie du post-mortem.
:::
