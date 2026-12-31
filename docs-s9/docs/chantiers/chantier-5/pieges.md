---
id: pieges
title: Pièges connus
sidebar_position: 7
---

# Pièges connus

Ceux de ce chantier sont moins techniques que les précédents. Ce sont des
pièges de conduite, et ils coûtent plus cher.

## Le redémarrage réflexe

Quelque chose ne marche pas, on redémarre le service. Ça soulage, et parfois
ça marche.

Et c'est le geste qui vous coûtera la séance, parce qu'il fait souvent
disparaître l'état dans lequel se trouvait le système sans rien expliquer.
Si la panne ne revient pas, vous avez un service rétabli et aucun
post-mortem. Si elle revient, vous avez perdu du temps et des preuves.

Redémarrez quand vous savez pourquoi vous redémarrez.

## Les trois claviers

Vous êtes trois, vous avez tous un poste, et c'est tentant d'explorer
chacun de son côté « pour aller plus vite ».

Vous irez moins vite. À deux actions simultanées, plus personne ne peut
attribuer un changement d'état à un geste, et votre chronologie devient un
récit approximatif.

Chercher à plusieurs, oui. Agir à plusieurs, non.

## La chronologie reconstruite à la fin

« On notera tout à la fin, pour l'instant on cherche. »

À la fin, vous aurez une heure précise — celle du moment où vous avez pensé
à regarder l'horloge — et des approximations pour tout le reste. Les
sources que vous auriez pu citer auront été écrasées par vos propres
manipulations.

Le scribe écrit pendant, ou le document n'existe pas.

## Les deux horloges

Votre poste et votre passerelle n'affichent pas forcément la même heure. La
passerelle n'a pas d'horloge sauvegardée et peut redémarrer sur une date
fausse de plusieurs mois.

Si vous bâtissez une chronologie en mélangeant des journaux de la passerelle
et des horodatages d'InfluxDB sans avoir vérifié l'écart, vous construirez
une séquence d'événements fausse — et vous en tirerez une cause fausse, avec
beaucoup d'assurance.

Vérifiez l'écart au début de la séance. Notez-le. Corrigez-le dans vos
calculs, ou pas, mais sachez qu'il existe.

## Le journal qui n'existait pas encore

Augmenter le niveau de journalisation en cours d'incident ne fait pas
apparaître le passé. Vous verrez ce qui se produit à partir de ce
changement, rien avant.

Ce n'est pas une raison de ne pas le faire — c'est une raison de noter
l'heure à laquelle vous l'avez fait, et de ne pas conclure « il n'y a rien
dans les journaux » alors que personne n'écrivait.

Rappels du chantier 2, qui font perdre vingt minutes à qui les a oubliés :
mosquitto n'écrit pas dans `journalctl` sur Debian, et `grep` a besoin de
`-a` sur son fichier.

## La première explication plausible

Elle arrive vite, elle est cohérente avec ce que vous avez vu, et elle est
fausse une fois sur deux.

Le test : énoncez-la, puis demandez-vous **ce qui devrait être vrai par
ailleurs** si elle l'était. Allez le vérifier. Si ça ne l'est pas,
l'explication tombe, et vous venez de gagner du temps plutôt que d'en perdre.

## Confondre « plus de données » et « le device est mort »

Vous l'avez déjà rencontré au chantier 3, et il reviendra aujourd'hui sous
une autre forme.

Une absence de données dans la base ne dit pas où la donnée s'est arrêtée.
Elle peut manquer parce que l'objet ne publie plus, ou parce que quelque
chose entre l'objet et la base ne fait plus son travail. Ce sont deux pannes
sans rapport, et la commande qui les départage est la première de l'échelle
de diagnostic.

## Réparer avant de copier

Trois minutes de copie avant le premier geste de réparation. Configuration,
journaux, et l'heure de la copie.

C'est le conseil le plus facile à suivre et le plus souvent oublié, parce
qu'au moment où il faudrait le suivre, tout le monde veut rétablir le
service.

## Écrire un post-mortem qui accuse

« Le problème vient de l'étudiant qui a modifié la configuration. »

Outre que c'est inutile, c'est un contresens sur l'exercice. Si une
modification sans vérification suffit à casser le système sans que personne
ne s'en aperçoive, le problème est là — pas dans la main qui l'a faite.

Cherchez ce qui a permis que ça arrive et ce qui a permis que ça passe
inaperçu. C'est ce qu'on vous notera.
