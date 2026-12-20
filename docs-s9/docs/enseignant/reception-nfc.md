---
id: reception-nfc
title: À faire à réception du matériel NFC
sidebar_position: 6
---

# À faire à réception du matériel NFC

:::warning[Rien de cette page n'a été éprouvé]
Le matériel n'était pas arrivé au moment de la rédaction. Les adresses, les
pièges et l'ordre des travaux viennent de la documentation du constructeur et
du code existant, pas du banc. Traitez cette page comme un plan de travail, pas
comme un corrigé : chaque étape porte son critère de vérification, et c'est en
les jouant qu'on saura ce qui est faux.
:::

Commandé : **10 × X-NUCLEO-NFC07A1** (ST25DV64KC, antenne 54 mm, connecteur
Arduino) et **2 × ANT7-T-25DV64KC** (même puce, antenne 14 mm, sorties sur
pastilles).

Les dix premières équipent les îlots. Les deux secondes servent au banc et à
montrer à quoi ressemble le composant dans un vrai produit, à côté de la carte
d'évaluation — c'est le module 1 qui en profite.

## 1. Le câblage

Le X-NUCLEO-NFC07A1 est une carte fille pour Nucleo. On n'en utilise que
quatre ou cinq signaux, pris sur les connecteurs Arduino :

| Signal | Rôle |
|---|---|
| `SDA`, `SCL` | bus I²C vers l'ESP32-C6 |
| `3V3`, `GND` | alimentation |
| `GPO` | interruption « un lecteur vient d'écrire » |

**Identifiez les broches sur la notice de la carte avant de câbler.** Le GPO
est routé vers une broche numérique du connecteur Arduino, parfois
sélectionnable par pont de soudure — ça ne se devine pas, et se tromper fait
perdre l'interruption sans aucun message.

Côté ESP32-C6, n'importe quelle GPIO libre convient, l'I²C passant par la
matrice de connexion. **Évitez** GPIO8, GPIO9 et GPIO15, qui sont des broches
de configuration au démarrage, et GPIO12/GPIO13, utilisées par l'USB natif —
celui-là même qui porte la console.

Proposition de départ, à confirmer sur le brochage de votre carte :

```
SDA  -> GPIO6
SCL  -> GPIO7
GPO  -> GPIO10
```

## 2. L'ordre des travaux

L'ordre compte. Chaque étape élimine une cause, et les sauter revient à
chercher une panne dans trois couches à la fois.

### a. Le tag seul, sans ESP32

Alimentez la carte en 3V3/GND, rien d'autre. Approchez un téléphone avec
**ST25 NFC Tap** ou **NFC Tools** et écrivez un enregistrement texte quelconque.

*Critère :* le téléphone voit le tag, écrit, et relit ce qu'il a écrit.

Cette étape ne teste que la radio et l'application. Si elle échoue, inutile de
soupçonner l'I²C.

:::info[Le formatage initial]
Un tag neuf n'est pas nécessairement formaté NDEF. Il lui faut un fichier CC
— *Capability Container* — qui décrit sa taille et ses droits. ST25 NFC Tap
sait l'initialiser ; NFC Tools propose un « formatage ».

À faire une fois sur les dix cartes, en préparation. Ce n'est pas une étape
étudiante : c'est exactement le genre de détail qui transforme trente minutes
de TP en une heure et demie.
:::

### b. Le bus I²C, sans radio

Téléphone écarté. Faites lire l'UID du composant par l'ESP32.

*Critère :* un UID non nul, stable d'une lecture à l'autre.

C'est la preuve du câblage, et elle est indépendante de tout le reste.

### c. Lire ce que le téléphone a écrit

Écrivez les trois lignes depuis le téléphone, relisez la mémoire utilisateur
depuis l'ESP32, et affichez-la en hexadécimal **avant** de l'analyser.

*Critère :* vous reconnaissez `ssid=`, `psk=` et `token=` dans le vidage.

:::danger[L'en-tête du type texte]
Un enregistrement NDEF de type texte ne commence pas par le texte. Il porte un
octet d'état puis un code de langue — typiquement `02 65 6E` pour « en ».
S'y ajoute l'en-tête du message NDEF lui-même.

`ilot_ndef_analyser()` attend le **texte seul**. C'est au pilote de retirer ce
qui précède. Si vous lui passez le tampon brut, la première ligne sera
`\x02enssid=ilot-3` et l'analyseur répondra « ssid absent » — un message juste
qui désigne le mauvais coupable.
:::

### d. Le GPO

Configurez le GPO pour qu'il signale la fin d'une écriture RF, puis installez
une interruption sur la GPIO correspondante.

*Critère :* approcher le téléphone et écrire déclenche l'interruption, une
seule fois par écriture.

:::warning[La configuration système demande un mot de passe]
Les registres de configuration système sont en écriture protégée par un mot de
passe I²C de 64 bits, qu'il faut présenter pour ouvrir une session de sécurité.
Sur un composant vierge il vaut zéro, mais la séquence de présentation reste
obligatoire.

Les registres **dynamiques**, eux, sont accessibles sans session. Ils sont
volatils : une configuration du GPO qui disparaît au redémarrage vient de là.
:::

### e. Brancher sur la file existante

Le reste du firmware est déjà écrit pour ça. Le pilote n'a qu'à appeler
`deposer()` dans `ilot_tag.c` avec le texte extrait, puis basculer la source
dans `menuconfig`.

*Critère :* présenter un tag produit exactement la même séquence de journaux
que la commande `provision`, à la ligne d'origine près.

**Rien d'autre ne doit changer** — ni l'analyseur, ni l'enrôlement, ni la
machine à états, ni le stockage. Si vous vous retrouvez à modifier un autre
fichier, c'est que la frontière a été franchie au mauvais endroit.

### f. La récupération d'énergie

La démonstration qui marque : provisionner une carte **non alimentée**.

Le champ du lecteur alimente le tag, le tag alimente le microcontrôleur par sa
sortie EH. La notice de l'ANT7 mentionne la carte DEMO-CR95HF-A, mais la page
produit de ST parle de n'importe quelle carte lecteur ST25R — et vous avez une
X-NUCLEO-NFC05A1, plus puissante qu'un CR95HF.

*Critère :* à vérifier au banc. Le budget d'énergie d'un ESP32-C6 en Wi-Fi est
sans commune mesure avec ce qu'une antenne de 14 mm peut récolter : attendez-vous
à ce que ça suffise pour lire le tag, pas pour émettre. Ne le promettez pas aux
étudiants avant de l'avoir vu.

## 3. Le composant ESP-IDF existant

Il en existe un, `pedrominatel/st25dv`, qui couvre presque tout le besoin :
création du périphérique sur un bus `i2c_master`, lecture et écriture de la
mémoire utilisateur, écriture du fichier CC, lecture NDEF brute, détection de
champ, configuration du GPO et récupération d'énergie.

```
idf.py add-dependency "pedrominatel/st25dv^0.1.0"
```

**À prendre comme point de départ, pas comme une dépendance de confiance.**
Version 0.1.0, une soixantaine de téléchargements, publié il y a plusieurs
mois, aucune version d'ESP-IDF annoncée. Pour un cours qui doit tourner
plusieurs années, évaluez-le d'abord ; s'il convient, figez la version.

S'il ne convient pas, l'accès direct n'a rien d'effrayant : deux adresses I²C,
un offset 16 bits en gros-boutiste, et des lectures séquentielles.

## 4. Les points qui ne se devinent pas

| Point | Valeur |
|---|---|
| Adresse I²C, mémoire utilisateur et registres dynamiques | `0x53` en 7 bits |
| Adresse I²C, configuration système | `0x57` en 7 bits |
| Offset mémoire | 16 bits, gros-boutiste, après l'adresse |
| Registres dynamiques | `0x2000`–`0x2007` via `0x53` |
| Registre GPO persistant | `0x0000` via `0x57`, session requise |
| En-tête d'un texte NDEF | octet d'état + code de langue, à retirer |

Un `i2cdetect` sur le bus doit montrer **deux** adresses, `53` et `57`. N'en
voir qu'une, ou aucune, est un problème de câblage ou d'alimentation, pas de
logiciel.

## 5. Ce qui change dans la documentation étudiante

Une fois la chaîne validée, le chantier 2 gagne une étape, entre
*Le cycle d'enrôlement, à la main* et *Le device s'enrôle lui-même* :

**3. Écrire le tag** — environ 30 minutes.

- installer l'application sur un téléphone de l'îlot
- recopier les trois lignes depuis la passerelle, écrire le tag
- relire le tag avec l'application pour vérifier
- présenter le tag à la carte, observer la même séquence qu'avec `provision`
- questions : que se passe-t-il si on représente le même tag ? si on le
  présente à un **autre** device ? pourquoi l'application ne demande-t-elle
  rien à personne ?

L'étape suivante conserve `provision` comme solution de repli, pour les
binômes dont le device n'a pas de tag — on n'en équipera qu'un par îlot.

Et l'encart *Ce que cette commande remplace* dans `device.md` devra être
reformulé : il ne décrira plus une intention, mais renverra à l'étape qui
précède.

## 6. Le reste à arbitrer

**Une application dédiée** supprimerait la transcription manuelle du jeton :
elle le demanderait elle-même au service d'enrôlement, puis écrirait le tag
dans le même geste. C'est ce que fait une vraie application de technicien, et
c'est une journée de travail en Flutter avec `nfc_manager`.

Hors périmètre des 24 heures, et sans effet sur ce que les étudiants
apprennent. Bon sujet de projet pour un étudiant, ou pour une seconde édition.
