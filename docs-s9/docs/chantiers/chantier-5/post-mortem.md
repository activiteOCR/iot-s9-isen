---
id: post-mortem
title: 4. Le post-mortem
sidebar_position: 6
---

# Le post-mortem

**60 minutes.** C'est le livrable de la séance et le document de votre
soutenance. Il n'y en aura pas d'autre.

## À quoi il sert

Pas à raconter votre après-midi. Un post-mortem est écrit **pour quelqu'un
d'autre** : un collègue qui n'était pas là et qui, dans six mois, verra le
même symptôme.

Ce lecteur-là se moque de vos émotions et de l'ordre dans lequel vous avez eu
vos idées. Il veut savoir ce qui s'est passé, comment vous l'avez su, et ce
qu'il faut changer pour que ça ne recommence pas.

:::info[Un post-mortem n'accuse personne]
C'est la règle du genre, et elle n'est pas de la politesse. Une culture qui
cherche un coupable obtient des incidents cachés ; une culture qui cherche
une cause obtient des systèmes qui s'améliorent.

Écrivez « la configuration a été modifiée sans vérification », pas « X a
modifié la configuration ». Y compris quand X, c'est vous.
:::

## Le gabarit

Six sections. Respectez l'ordre et les titres : tous les îlots présenteront
le même incident, et des documents comparables font une soutenance utile.

### 1. Résumé

Cinq lignes maximum, lisibles sans rien connaître du reste.

Ce qui est tombé, pendant combien de temps, qui ou quoi était affecté, et
comment ça s'est terminé. Quelqu'un qui ne lit que ce paragraphe doit
pouvoir en parler correctement.

### 2. Chronologie

Un tableau. Une ligne par événement, une heure par ligne.

| Heure | Événement | Source |
|---|---|---|
| 16:42 | dernière mesure reçue de `dev-xxxxxx` | InfluxDB |
| 16:47 | alerte `Device muet` en état `Firing` | Grafana |
| 16:48 | constat par l'équipe | — |

La colonne **Source** n'est pas décorative. Elle distingue ce que vous avez
mesuré de ce dont vous vous souvenez. Une ligne sans source est une ligne
que vous ne pourrez pas défendre.

Commencez avant l'incident, par l'état normal. Terminez après le
rétablissement.

### 3. Détection

**C'est la section la plus importante du document, et celle qui pèse le plus
dans la note.**

Répondez à trois questions, sans arrondir les angles :

- **Comment l'avez-vous su ?** Votre alerte, votre tableau de bord, un
  collègue, ou l'enseignant ?
- **Combien de temps s'est écoulé** entre le début réel de l'incident et le
  moment où vous l'avez su ?
- **Auriez-vous fini par le savoir** si personne ne vous avait rien dit ?

Cette troisième question est la vraie. Pour beaucoup de pannes de ce genre,
la réponse honnête est non — ou pas avant plusieurs heures. Si c'est votre
cas, écrivez-le. Un îlot qui reconnaît que sa supervision ne l'aurait pas
prévenu, et qui explique pourquoi, est mieux noté qu'un îlot qui laisse
entendre le contraire.

Reliez cette réponse aux choix du chantier 3 : votre seuil, votre fenêtre,
votre *pending period*, les panneaux que vous aviez ajoutés ou pas.

### 4. Analyse

Les trois niveaux, séparés et nommés.

**Symptôme** — ce qui était visible.

**Cause immédiate** — le maillon qui ne faisait pas son travail, établi par
une observation que vous citez.

**Cause racine** — ce qui a mis le système dans cet état, et ce qui a permis
que ça passe inaperçu. Il y en a souvent deux : la cause technique, et
l'absence de garde-fou.

Ajoutez **ce que vous avez écarté**, et sur quelle preuve. Cette liste montre
votre raisonnement ; sans elle, votre conclusion ressemble à une devinette
heureuse.

### 5. Résolution

Ce que vous avez fait, dans l'ordre, et ce qui a eu de l'effet.

Précisez si vous avez traité la cause ou fait disparaître le symptôme. Et
dites comment vous avez vérifié le rétablissement — « ça remarche » ne
compte pas.

### 6. Pour que ça ne recommence pas

Trois actions maximum, concrètes, chacune avec le problème qu'elle traite.

Distinguez **prévenir** (que la panne n'arrive plus) de **détecter** (qu'elle
ne passe plus inaperçue). Les deux comptent, et la seconde est souvent la
plus réaliste : on ne peut pas empêcher toutes les pannes, on peut faire en
sorte de les apprendre vite.

:::warning[Ce qui ne vaut rien dans cette section]
« Être plus vigilants. » « Mieux documenter. » « Faire attention aux
configurations. »

Ce ne sont pas des actions, ce sont des intentions. Une action a un sujet,
un objet et un moyen de vérifier qu'elle a été faite. Si vous ne pouvez pas
dire comment on constaterait qu'elle est en place, ce n'en est pas une.
:::

## Format et longueur

Deux à trois pages. Un document plus long ne sera pas lu, et vous ne le
présenterez pas en vingt minutes.

Les captures servent de preuves, pas d'illustrations : chacune doit être
appelée par une ligne de la chronologie ou de l'analyse.

## Ce qu'on vous demandera en soutenance

Pour que vous sachiez où porter l'effort :

1. À quelle heure l'incident a-t-il commencé, et comment le savez-vous ?
2. Qu'avez-vous écarté, et sur quelle preuve ?
3. Auriez-vous été prévenus sans qu'on vous le dise ?
4. Votre première action aurait-elle pu aggraver les choses ?
5. Un autre îlot a eu le même incident et l'a vu plus vite que vous. Pourquoi ?

La cinquième question est la plus intéressante, et vous ne pourrez y répondre
qu'en écoutant les autres soutenances. C'est voulu.
