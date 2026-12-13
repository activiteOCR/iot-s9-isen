---
id: objectifs
title: Objectifs et livrables
sidebar_position: 1
---

# Chantier 2 — Provisionner un device

**Durée : 3 heures.** À l'issue, vous savez donner une identité à un objet qui
n'en a pas, sans jamais mettre de secret dans son firmware.

## La vraie question

Au chantier 1, votre device s'est connecté. Regardez comment : le SSID, la clé
WPA et son identifiant étaient dans `menuconfig`, donc **compilés dans le
binaire**.

Ça marche pour une carte sur un bureau. Posez-vous la question à l'échelle d'un
produit :

- Un binaire par device, à construire, signer et distribuer individuellement ?
- Ou un seul binaire, contenant la clé de tout le parc, qu'il suffit
  d'extraire une fois pour compromettre l'ensemble ?

Les deux réponses sont mauvaises. Et la seconde n'est pas théorique : vous
allez lire la clé dans le binaire, en une commande, à la première étape.

**Le problème du provisioning est celui-ci :** comment un objet fabriqué en
série, strictement identique à ses dix mille frères, acquiert-il une identité
qui n'appartient qu'à lui — et comment la lui retire-t-on le jour où il est
compromis ?

## Ce qu'on construit

Le firmware ne contient plus rien. Le device démarre vierge et attend. On lui
présente, par un geste physique, trois informations : le réseau, sa clé, et un
**jeton à usage unique**. Il s'associe, échange ce jeton contre des
identifiants MQTT qui n'appartiennent qu'à lui, et les garde.

Le jeton ne vaut qu'une fois et il expire. Le voler après coup ne sert à rien.

## Compétences visées

- Constater qu'un secret compilé est un secret public
- Distinguer authentification et autorisation, et les voir échouer séparément
- Mettre en œuvre un cycle d'enrôlement à usage unique
- Lire une ACL MQTT et mesurer ce qu'elle interdit
- Révoquer un device, et mesurer le délai réel de la révocation

## Livrables

| Livrable | Forme | Quand |
|---|---|---|
| Le secret extrait du binaire v1 | capture | en séance |
| Les trois refus d'enrôlement | tableau | en séance |
| Un device enrôlé, télémétrie à l'appui | capture | en séance |
| Preuve de l'isolation ACL | extrait de journal | en séance |
| Mesure du délai de révocation | 10 lignes | fin de séance |

## Déroulé

1. [Lire le secret dans le binaire](./secret) — 20 min
2. [Le cycle d'enrôlement, à la main](./enrolement) — 40 min
3. [Le device s'enrôle lui-même](./device) — 45 min
4. [Ce que le device n'a pas le droit de faire](./isolation) — 30 min
5. [Révoquer](./revocation) — 25 min

:::info[Prérequis]
Votre device doit être en service et publier sa télémétrie — c'est l'acquis du
[chantier 1](../chantier-1/objectifs). Votre passerelle et votre poste doivent
communiquer, vérifié au [chantier 0](../chantier-0/validation).
:::

:::warning[Ce chantier casse votre device du chantier 1]
À l'étape 2, la passerelle cesse d'accepter les connexions anonymes. Votre
device du chantier 1 tombera hors service et y restera jusqu'à ce que vous
l'ayez enrôlé à l'étape 3.

C'est voulu. Ne le réparez pas, traversez-le.
:::
