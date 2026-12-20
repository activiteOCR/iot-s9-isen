---
id: evaluation
title: Comment vous êtes évalués
sidebar_position: 2
---

# Comment vous êtes évalués

Pas d'examen écrit, pas de QCM. Ce cours évalue ce que vous produisez pendant
les séances, et votre capacité à rendre compte d'un incident que vous avez
traité.

## La répartition

| | Poids |
|---|---|
| Contrôle continu — les six chantiers | 70 % |
| Soutenance — post-mortem d'incident | 30 % |

**La note est collective.** Un îlot, une note. Vous êtes trois, et
l'exploitation d'un système est un travail d'équipe : c'est le résultat de
l'îlot qui compte, pas la somme des contributions.

## Le contrôle continu

Chaque chantier déclare ses livrables dans sa page *Objectifs*. Ils sont courts
et concrets : une capture, un tableau de cinq lignes, une note de dix lignes.
Rien à rédiger le soir.

Ils se rendent **en fin de séance**, pas plus tard. Un livrable produit sur le
moment, avec le système sous les yeux, vaut mieux qu'un rapport reconstitué de
mémoire trois jours après — et c'est aussi comme ça que se tient un journal
d'exploitation.

Les six chantiers ne pèsent pas tout à fait pareil : les deux premiers sont
plus courts et comptent un peu moins.

## Ce qui est valorisé

Trois critères reviennent dans toutes les grilles.

**L'utilité opérationnelle.** Un schéma est noté sur ce qu'un collègue
n'ayant jamais vu votre îlot pourrait en faire. Ni l'esthétique ni
l'exhaustivité ne rapportent de points.

**La preuve plutôt que l'affirmation.** « Le device ne publiait plus » ne vaut
rien sans l'extrait de journal qui le montre. Dire ce qu'on a constaté, et
d'où on le tient, est la moitié du métier.

**Le raisonnement plutôt que le résultat.** Plusieurs livrables sont des notes
de dix lignes sur un choix de conception, pas des manipulations. Elles pèsent
souvent plus lourd que la manipulation elle-même, parce qu'elles sont ce qui
reste quand l'outil aura changé.

## La soutenance

Vingt minutes par îlot, en fin de cours : vous présentez le **post-mortem** de
l'incident que vous avez traité au chantier 5.

C'est l'exercice réel du métier. Après une panne, une équipe écrit ce qui
s'est passé, comment elle l'a trouvé, et ce qu'elle change pour que ça ne se
reproduise pas — ou que ça se voie plus tôt.

Ce qu'on attend :

- **le symptôme**, tel qu'il est apparu, avec son périmètre et son horodatage ;
- **la démarche**, reconstituable : ce que vous avez soupçonné, ce que vous avez
  écarté, et sur quelle preuve ;
- **la résolution**, et comment vous avez vérifié qu'elle tenait ;
- **ce que vous changeriez** : au système, à l'instrumentation, à la procédure.

Deux choses comptent plus que vous ne l'imaginez.

Un post-mortem qui conclut « ça remarchait après un redémarrage » sans savoir
pourquoi n'en est pas un. Le diagnostic est l'objet de l'exercice ; la
résolution n'en est que la conséquence.

Et le post-mortem est **sans mise en cause**. On y parle de ce qui a rendu
l'erreur possible, jamais de qui l'a faite. Une équipe qui cherche un coupable
cesse de remonter les pannes, et le système devient aveugle. C'est une règle
de métier, et elle s'applique ici.

:::tip[Les pannes sont de la matière]
Vous allez en rencontrer. Certaines sont dans les pages *Pièges connus*,
d'autres non — et toutes les séances de préparation de ce cours en ont produit
d'inattendues.

Une panne instruite et documentée est un bon livrable. Une séance où tout a
marché du premier coup n'apprend rien.
:::
