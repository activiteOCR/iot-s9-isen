---
id: secret
title: 1. Lire le secret dans le binaire
sidebar_position: 3
---

# Lire le secret dans le binaire

**20 minutes.** Aucune carte branchée, aucune passerelle. Juste deux fichiers
et une commande.

## Ce que contient le firmware du chantier 1

Au chantier 1, vous avez saisi le SSID et la clé WPA dans `menuconfig`. Ces
valeurs deviennent des constantes de compilation, et une constante de
compilation finit dans le binaire. En clair.

Vérifiez-le :

```powershell
Select-String -Path C:\esp\ilot-device\build\ilot-device.bin `
              -Pattern "ilot-" -Encoding Byte
```

:::tip[Vérification]
La clé WPA de votre îlot s'affiche. Faites-en une capture : c'est le premier
livrable.
:::

Sous Linux ou Git Bash, l'équivalent est plus lisible :

```bash
strings build/ilot-device.bin | grep -i "ilot-"
```

Maintenant la même commande sur le binaire du chantier 2 :

```powershell
Select-String -Path C:\esp\ilot-device-provisionne\build\ilot-device.bin `
              -Pattern "ilot-" -Encoding Byte
```

Rien.

## Ce que ça change

Il ne s'agit pas d'une faiblesse du chiffrement, ni d'une erreur de
programmation. Le binaire fait exactement ce qu'on lui a demandé. Le problème
est en amont, dans la décision de mettre la clé dedans.

Et cette décision a deux issues possibles, toutes les deux mauvaises.

**Un binaire par device.** Chacun porte son identifiant et ses secrets. Il faut
alors construire, versionner, signer et distribuer dix mille artefacts
différents. La mise à jour à distance du chantier 4 devient ingérable : quel
binaire envoyer à quel device ?

**Un binaire pour tous.** Un seul artefact, mais il contient la clé du parc
entier. N'importe qui ayant accès à un seul device — un objet volé, une carte
récupérée dans une benne, un firmware téléchargé depuis votre site de
support — tient tout le reste.

## Questions

Répondez par écrit, en quelques lignes chacune. Ce sont elles qui comptent
dans cette étape, pas la commande.

1. Le chiffrement de flash de l'ESP32 empêcherait de lire la clé dans le
   binaire. Pourquoi cela ne résout-il quand même pas le problème ?

2. Votre device est en panne et part en réparation chez un prestataire. Que
   faut-il pouvoir faire, et que la v1 ne permet pas ?

3. Vous découvrez qu'un device a été compromis. Avec la v1, quelle est
   l'action corrective ? Combien de devices affecte-t-elle ?

4. Un collègue propose de garder la clé dans le binaire mais de la découper en
   morceaux dans quatre variables différentes, reconstituées à l'exécution.
   Qu'en pensez-vous ?

:::info[Vocabulaire]
On appelle **provisioning** l'opération qui donne à un objet fabriqué en série
une identité qui n'appartient qu'à lui. Elle a lieu une fois, à la mise en
service — en fin de ligne de production, à l'installation, ou au premier
démarrage chez le client.
:::
