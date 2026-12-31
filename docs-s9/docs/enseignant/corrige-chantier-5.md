---
id: corrige-chantier-5
title: Corrigé — Chantier 5 (incident)
sidebar_position: 8
---

# Corrigé — Chantier 5

:::danger[Ce document ne doit pas atteindre les étudiants]
`PUBLIC_BUILD=1` exclut `enseignant/**` du **site**, pas du **dépôt**. Si les
étudiants clonent ce dépôt, ils repartent avec cette page, et le chantier 5
n'existe plus.

Le dépôt étudiant doit être séparé — `ilot-s9/ilot-s9-laptop/` et
`firmware/`, rien d'autre — avant la première séance. Tant que ce n'est pas
fait, ne communiquez pas l'URL de ce dépôt-ci.
:::

:::warning[Ce chantier n'a pas encore été éprouvé au banc]
Contrairement aux cinq autres, il a été écrit avant d'avoir tourné sur une
vraie passerelle. L'outil d'injection est couvert par un banc d'essai de
trente-quatre vérifications, mais hors passerelle, avec le broker simulé.

Trois points restent à confirmer sur matériel avant la première séance :

- que `systemctl reload mosquitto` relise bien `devices.acl`, et que le refus
  s'applique à un client **déjà connecté** — c'est exactement le genre
  d'hypothèse qui s'est révélée fausse sur la révocation au chantier 2 ;
- que le topic d'état reste bien `online` pendant toute la panne ;
- le délai réel entre l'injection et le premier point manquant.

Une répétition d'une demi-heure sur un îlot suffit.
:::

## Le scénario

Un device par îlot perd le droit d'écrire sur ses topics de télémétrie. Ses
événements, son état et ses abonnements restent intacts.

```
user dev-xxxxxx
#topic write tel/dev-xxxxxx/#     ← seule cette ligne
topic write evt/dev-xxxxxx/#
topic write st/dev-xxxxxx
topic read  cmd/dev-xxxxxx/#
```

**Pourquoi celle-là.** La télémétrie est publiée en QoS 0 : le broker
n'accuse rien, donc un refus ne remonte jamais au publieur. Le device
continue de publier dans le vide, sa console n'affiche rien, il ne redémarre
pas. Sa connexion reste ouverte, donc son topic d'état continue d'annoncer
`online`. Le refus n'apparaît que dans le journal du broker, et seulement en
niveau `debug` — celui qu'ils ont appris à activer au chantier 2.

Les autres devices de l'îlot publient normalement. Le tableau de bord est
vert aux deux tiers.

**Ce qu'elle audite.** L'ACL du chantier 2. La présence par l'absence du
chantier 3 — seul ce panneau-là la voit. Et le trou qu'on leur a fait nommer
à la fin du chantier 3 : une défaillance d'un device sur trois, invisible
dans l'agrégat.

Avec une conséquence qui tombe toute seule : **leur alerte ne nomme le
device que s'ils ont gardé `_time`** dans la requête. Ceux qui ont sauté le
piège du chantier 3 reçoivent « un device est muet » et doivent le chercher
à la main. Le prix du raccourci, payé sans que personne ait eu à le leur
dire.

## La préparation

### Avant la séance, sur chaque passerelle

L'outil est `injecter-panne`, installé en 750 dans `/usr/local/sbin` par
`install-provisioning.sh`. Vérifiez d'abord l'état des lieux :

```bash
sudo injecter-panne
```

Il liste les devices muselables de l'îlot, annonce la cible par défaut — le
device du milieu par ordre alphabétique, ni le premier ni le dernier — et
prévient s'il n'y en a qu'un seul enrôlé, auquel cas la panne coupe toute la
télémétrie de l'îlot et devient beaucoup plus facile à trouver.

### Régler l'horloge, puis programmer

Dans cet ordre, et c'est important.

```bash
sudo timedatectl set-time "AAAA-MM-JJ HH:MM:SS"
sudo touch /var/lib/systemd/timesync/clock
sudo injecter-panne --programmer 90
```

Le décompte est **relatif**, pas absolu. Les passerelles n'ont pas de RTC et
systemd restaure l'heure depuis l'horodatage d'un fichier au démarrage : une
heure absolue ferait partir la panne au mauvais moment, ou jamais.

La programmation pose un minuteur systemd transitoire, et non une tâche
`at` : le paquet `at` n'est pas installé sur les passerelles, et une fois
`eth0` en statique sans passerelle par défaut, plus rien ne s'installe.

```bash
systemctl list-timers injection-panne.timer   # vérifier
systemctl stop injection-panne.timer          # annuler
```

Comptez le délai depuis l'instant où vous lancez la commande sur la dernière
passerelle, pour que les îlots basculent à peu près ensemble. Vingt minutes
de cadrage plus une marge donnent un délai de l'ordre de 30 à 40 minutes —
ajustez selon votre propre déroulé.

### Le jour même, en fin de séance

```bash
sudo injecter-panne --reparer --tous
```

Y compris sur les îlots qui ont réparé eux-mêmes : la commande ne fait rien
s'il n'y a pas de panne en cours, et ça évite de laisser un îlot cassé pour
l'année prochaine.

## Déroulé des trois heures

| Moment | Ce qui se passe |
|---|---|
| 0:00 – 0:20 | Cadrage, rôles, relevé de l'état normal |
| ~0:30 | La panne tombe, sans annonce |
| 0:30 – 1:30 | Détection et diagnostic |
| 1:30 – 2:00 | Réparation |
| 2:00 – 3:00 | Rédaction du post-mortem |

### La règle des 40 minutes

**À T+40 après l'injection, prévenez les îlots qui n'ont toujours rien vu.**

Ils peuvent alors travailler, mais leur post-mortem devra porter la ligne
« nous avons été informés par un tiers ». C'est la phrase la plus accablante
d'un post-mortem réel, et elle vaut mieux qu'une mauvaise note : ils la
relieront tout seuls aux seuils qu'ils ont choisis au chantier 3.

Dites-la sans commentaire ni reproche. L'effet pédagogique vient du fait,
pas du ton.

### Ce que vous obtiendrez

Des délais de détection très différents d'un îlot à l'autre, tous
explicables par leurs propres choix. C'est le matériau de la soutenance : le
même incident, à la même seconde, et un écart qu'ils ont fabriqué eux-mêmes
trois heures plus tôt.

Relevez ces délais pour vous. Ils ne sauront pas comparer sans vous.

## Ce qui va se passer en vrai

**Le redémarrage réflexe.** Le premier geste de beaucoup sera de redémarrer
mosquitto sur la passerelle. Ça ne répare rien — l'ACL est relue au
démarrage et la ligne est toujours commentée — mais ça peut brouiller leur
chronologie. Laissez faire, c'est dans leur post-mortem que ça se paiera.

**La piste du device.** Ils vont d'abord soupçonner l'objet : console série,
reset, parfois demande de reflashage. Rappelez la règle du jeu, et laissez-les
constater que le device publie.

**Le niveau de journalisation.** Les îlots qui ont laissé `log_type all` du
chantier 2 verront les `Denied PUBLISH` tout de suite. Les autres devront
l'activer et comprendre qu'ils ne verront que la suite. C'est une différence
légitime entre îlots : la conséquence d'un choix antérieur.

**La fausse cause racine.** Beaucoup s'arrêteront à « la ligne était
commentée dans l'ACL ». C'est la cause immédiate. La cause racine est double :
une modification de configuration appliquée sans vérification, et l'absence
de tout garde-fou qui aurait signalé qu'un device authentifié ne publiait
plus. En soutenance, c'est la question à poser.

**Le temps de rédaction.** Ils en manqueront. Tenez l'heure : à T+2:00, on
écrit, même si le diagnostic n'est pas bouclé. Un post-mortem incomplet mais
honnête est un livrable ; une séance sans livrable n'en est pas une.

## Les réponses attendues

**Le début de l'incident** se date avec le dernier point reçu du device
concerné, dans InfluxDB. Une réponse qui donne l'heure du constat au lieu de
l'heure du début est fausse, et c'est l'erreur la plus fréquente.

**Le périmètre** : un seul device, un seul type de message. Les îlots qui
notent que les événements et l'état continuent de passer ont fait le travail
— c'est l'observation qui élimine le réseau, le bridge, Telegraf et InfluxDB
d'un seul coup.

**Ce qu'ils auraient dû écarter, et comment :**

| Hypothèse | Ce qui l'écarte |
|---|---|
| Le device est tombé | Sa console tourne, son état est `online`, ses événements arrivent |
| Le réseau ou le bridge | Les autres devices publient par le même chemin |
| Telegraf ou InfluxDB | Les autres devices sont écrits normalement |
| Le tableau de bord | La requête fonctionne pour les autres devices |

**La détection.** La table de silence du chantier 3 vire au rouge pour ce
device. L'alerte `Device muet` se déclenche. Un îlot qui n'a construit aucun
des deux ne verra rien : son tableau de bord affiche deux courbes au lieu de
trois, ce qui ne saute pas aux yeux.

**La prévention.** Les réponses solides : une alerte sur les refus du broker,
qui détecte directement la cause ; une revue des modifications d'ACL ; et une
supervision qui compare les devices présents à une liste des devices attendus
— exactement le trou qu'ils ont nommé au chantier 3, et dont la liste existe
déjà dans `devices.acl`.

## Ce qu'on peut laisser passer

Qu'ils ne trouvent pas la cause. La note porte sur la conduite, la
chronologie et l'honnêteté de la section détection, pas sur la réussite.

Qu'ils aient redémarré des choses au début. Tout le monde le fait. Ce qui
compte est qu'ils l'aient noté.

Ce qu'on ne laisse pas passer : une chronologie sans sources, une cause
affirmée sans preuve, et une section détection qui laisse entendre qu'ils
ont été prévenus par leur supervision alors que vous êtes allé les chercher.
Vous saurez. Notez les heures de votre côté.
