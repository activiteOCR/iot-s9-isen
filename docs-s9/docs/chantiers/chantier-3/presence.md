---
id: presence
title: 2. Qui est vivant ?
sidebar_position: 4
---

# Qui est vivant ?

**40 minutes.** L'étape la plus importante du chantier. Vous allez démolir
l'indicateur que vous avez construit au chantier 1.

## L'indicateur évident

Au chantier 1, vous avez mis en place un topic d'état : `st/<id>`, retenu,
avec un *Last Will* qui publie `offline` quand le device disparaît. C'est
propre, c'est la méthode que tous les tutoriels enseignent, et elle est dans
votre base sous la mesure `etat`.

Regardez-la, dans *Explore* :

```
from(bucket: "iot")
  |> range(start: -2h)
  |> filter(fn: (r) => r._measurement == "etat")
  |> keep(columns: ["_time", "device", "_value"])
```

Une suite de `online` et de `offline`. Apparemment, vous savez qui est vivant.

## Première panne : couper l'alimentation

Notez l'heure, et débranchez votre device.

```bash
date +%T
```

Puis relancez la requête ci-dessus toutes les trente secondes et guettez le
`offline`.

:::tip[Ce qu'il faut relever]
Le délai entre l'instant où vous avez retiré le câble et l'instant du
`offline` dans la base. Chronométrez-le, ne l'estimez pas.
:::

Il ne sera pas immédiat, et c'est logique : un device débranché ne dit pas au
revoir. Le broker ne peut que constater son silence, et il ne le constate
qu'à l'expiration du *keepalive* — le battement de cœur négocié à la
connexion. Avant cette expiration, le broker considère le client comme
connecté et ne publie rien.

Votre indicateur de présence est donc **en retard**. De combien ? C'est votre
mesure, et elle dépend du keepalive de votre firmware.

## Seconde panne : le broker ferme la session

Rebranchez le device, attendez qu'il revienne.

Maintenant, faites-le couper par le broker plutôt que par la coupure
d'alimentation. Sur la passerelle :

```bash
date +%T
sudo mint-token --revoquer dev-xxxxxx
```

Vous avez déjà fait ce geste au chantier 2 et vous savez ce qu'il produit :
la session est fermée en quelques secondes, et les reconnexions sont
refusées par un `CONNACK (0, 5)`.

Regardez maintenant la mesure `etat` sur cette période.

:::danger[Relevé du banc, 20 décembre 2026]
Lors d'une révocation à 16h05, la série `etat` n'a enregistré **aucun**
`offline`. Elle a continué d'afficher `online` pendant les huit minutes où le
device était effectivement coupé.

Le même jour, un autre incident — une expiration de keepalive provoquée par un
saut d'horloge — a bien produit un `offline`. La différence ne tient donc pas
au hasard.

L'hypothèse de travail, non vérifiée dans le code à ce jour : lorsque le
broker ferme lui-même une session pour identifiants invalides, il ne publie
pas le *Last Will*. Si vous parvenez à l'infirmer ou à la confirmer, dites-le.
:::

## Ce que ça veut dire

Mettez vos deux mesures côte à côte. Votre indicateur de présence est :

- **en retard** quand l'objet perd son alimentation, sa radio ou sa batterie ;
- **absent** quand c'est l'infrastructure qui coupe le device.

Or le second cas est exactement celui où vous aimeriez être prévenu : un
device rejeté par le broker est un device mal configuré, compromis, ou
victime d'une erreur d'exploitation de votre part.

Le topic d'état n'est pas inutile — il reste la bonne façon de savoir qu'un
device est **parti proprement**. Mais il ne répond pas à la question « qui est
vivant ? », et il y répond en se trompant du côté rassurant, ce qui est le
pire des deux.

## L'indicateur qui tient

Un device vivant publie. Un device qui ne publie plus ne va pas bien, quelle
qu'en soit la raison — et peu importe qu'il ait dit au revoir ou non.

On ne lit donc plus un état : on mesure un **silence**.

```
from(bucket: "iot")
  |> range(start: -6h)
  |> filter(fn: (r) => r._measurement == "telemetrie")
  |> group(columns: ["ilot", "device"])
  |> last()
  |> map(fn: (r) => ({
      ilot: r.ilot,
      device: r.device,
      silence_s: (float(v: int(v: now())) - float(v: int(v: r._time))) / 1000000000.0
  }))
  |> group()
```

Lisez-la avant de l'exécuter, ligne à ligne : on regroupe par device, on garde
le dernier point de chacun, et on calcule l'écart entre maintenant et
l'horodatage de ce point. Basculez l'affichage sur **Table** — c'est un état
instantané, pas une série temporelle.

C'est exactement la requête du premier panneau de votre tableau de bord.
Ouvrez-le : vous la connaissez maintenant de l'intérieur.

:::warning[La fenêtre de six heures n'est pas décorative]
Mettez `range(start: -2m)` et refaites le test de la coupure d'alimentation.

Au bout de trois minutes, votre device muet **disparaît du résultat**. Plus de
ligne, donc plus rien à comparer à un seuil. Le capteur est mort et la
supervision n'a plus rien à signaler.

Alerter sur l'absence demande une fenêtre plus longue que la panne qu'on veut
détecter. C'est contre-intuitif, et ça se paie cher.
:::

## Le livrable

Deux captures et trois lignes :

- la série `etat` pendant la coupure d'alimentation, avec le délai mesuré ;
- la série `etat` pendant la révocation, montrant ce qu'elle n'a pas
  enregistré ;
- votre conclusion sur ce qu'on peut et ne peut pas demander à un *Last Will*.

## Questions

1. Le keepalive de votre firmware fixe le délai du premier cas. Le réduire à
   dix secondes rendrait la détection plus rapide. Citez deux raisons de ne
   pas le faire sur une flotte de dix mille objets sur batterie.

2. Votre requête calcule un silence à partir du dernier point reçu. Que
   renvoie-t-elle pour un device qui n'a **jamais** publié ? Est-ce le
   comportement que vous voulez ?

3. Un device publie sa télémétrie toutes les cinq secondes, un autre toutes
   les heures — un capteur sur pile, par exemple. Un seuil de silence unique
   peut-il convenir aux deux ? Proposez une solution.

4. On pourrait croire qu'il suffit de faire publier au device un message
   « je vais bien » périodique pour régler le problème. En quoi est-ce
   exactement la même chose que ce que vous venez de construire, et en quoi
   est-ce différent ?
