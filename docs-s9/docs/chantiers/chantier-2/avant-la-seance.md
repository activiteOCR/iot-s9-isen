---
id: avant-la-seance
title: Avant la séance
sidebar_position: 2
---

# À faire chez vous

Comptez vingt minutes. ESP-IDF est déjà installé depuis le chantier 1 : il ne
s'agit que de préparer le second projet et de le compiler une fois.

## 1. Récupérer le firmware du chantier

Mettez votre copie du dépôt à jour. Le dossier `firmware/` en contient
désormais **deux** :

```
firmware/
  ilot-device/                v1 — celui des chantiers 1 et 4
  ilot-device-provisionne/    v2 — celui-ci
```

Copiez le second dans un chemin court, à côté du premier :

```
C:\esp\ilot-device-provisionne
```

Gardez le premier. Vous en aurez besoin dès la première étape, et les deux
côte à côte sont la démonstration elle-même.

:::warning[Pas dans un dossier synchronisé]
OneDrive, Drive, Dropbox : la synchronisation verrouille des fichiers pendant
que le compilateur écrit dedans, et produit des erreurs d'accès que vous ne
reproduirez pas deux fois de suite. `C:\esp` convient.
:::

## 2. Compiler

```powershell
cd C:\esp\ilot-device-provisionne
idf.py set-target esp32c6
idf.py build
```

Plusieurs minutes, comme au chantier 1 — et c'est précisément pour ça qu'on le
fait chez soi.

:::tip[Vérification]
La compilation se termine par la taille du binaire et un rappel de la commande
de flash.
:::

## 3. Garder le binaire du chantier 1

Vérifiez que `C:\esp\ilot-device\build\ilot-device.bin` existe toujours. Si
vous avez fait du ménage, recompilez le projet v1 : la première étape de la
séance consiste à comparer les deux binaires, et sans l'ancien il n'y a rien à
comparer.

## 4. Éprouver l'analyseur, hors carte

Le firmware v2 lit une charge utile écrite par un tiers — un téléphone, dans
un tag. C'est la seule partie du code qui traite une entrée extérieure non
fiable, donc la seule livrée avec ses tests.

Sous Linux, WSL ou Git Bash :

```bash
cd firmware/ilot-device-provisionne/test
./lancer.sh
```

:::tip[Vérification]
`21 reussis, 0 echoues`. Les tests compilent avec `gcc` et les désinfecteurs
actifs — ni carte, ni ESP-IDF, ni passerelle.
:::

Prenez cinq minutes pour lire `test_ndef.c`. Les cas qu'il couvre — fins de
ligne Windows, valeur contenant un `=`, champ vide, dépassement, tampon non
terminé par un zéro — sont une bonne liste de ce qu'il faut se demander avant
de faire confiance à une entrée.

## Matériel

Votre carte ESP32-C6 et son câble USB-C de données, comme au chantier 1.
