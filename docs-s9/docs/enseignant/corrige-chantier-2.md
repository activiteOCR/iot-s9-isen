---
id: corrige-chantier-2
title: Corrigé — Chantier 2 (provisioning)
sidebar_position: 4
---

# Corrigé — Chantier 2

## Déroulé de séance

| Étape | Durée | Ce qui doit être obtenu |
|---|---|---|
| 1. Le secret dans le binaire | 20 min | la clé WPA lue à l'écran |
| 2. Enrôlement à la main | 40 min | les trois refus documentés |
| 3. Le device s'enrôle | 45 min | télémétrie sous le nouvel identifiant |
| 4. Isolation | 30 min | une ligne `Denied PUBLISH` |
| 5. Révocation | 25 min | le délai mesuré |

Le basculement en mode authentifié, à l'étape 2, met hors service tous les
devices du chantier 1. **Annoncez-le avant**, sinon la moitié de la salle
passera l'étape suivante à croire qu'elle a cassé quelque chose.

L'étape 1 n'a l'air de rien et c'est la plus importante. Ne la laissez pas
expédier en cinq minutes : les quatre questions valent mieux que la commande.

## Étape 1 — Le secret dans le binaire

**Le chiffrement de flash.** Il protège le binaire *au repos sur le device*,
contre quelqu'un qui dessouderait la mémoire. Il ne change rien au problème
posé : la clé reste commune à toute la flotte, elle est présente en clair dans
l'artefact de compilation sur votre serveur de build, et elle transite dans la
chaîne de distribution. Surtout, il ne crée toujours pas d'identité *par
device* : on ne peut toujours pas révoquer un objet sans révoquer les autres.

Bonne occasion de poser la distinction : protéger un secret et donner une
identité sont deux problèmes différents, et le premier ne résout jamais le
second.

**Le device qui part en réparation.** Il faut pouvoir le rendre anonyme avant
de le confier — retirer son identité, et la révoquer côté serveur. Avec la v1,
l'objet qui sort de l'atelier emporte la clé de l'îlot entier chez un tiers.
La réponse attendue est l'équivalent d'un retour à l'état d'usine, exactement
ce que fait `oublier` à l'étape 3.

**Le device compromis.** Avec la v1, la seule action corrective est de changer
la clé WPA, donc de recompiler et reflasher **tous** les devices de l'îlot. En
production, sur une flotte déployée, c'est une intervention physique sur
chaque objet. Autrement dit : en pratique, on ne le fait pas, et on vit avec
la compromission. C'est le vrai coût de la v1, et il est opérationnel avant
d'être technique.

**Découper la clé en quatre variables.** C'est de l'obscurcissement, pas de la
sécurité. Le binaire reconstitue la clé à l'exécution, donc elle est en mémoire
à un instant donné et le code qui la reconstitue est lisible dans le
désassemblage. Ça n'ajoute que quelques minutes de travail à qui sait lire du
RISC-V.

Le point à faire passer : la question n'est jamais « combien de temps pour
casser » mais « que se passe-t-il quand c'est cassé ». Ici, la réponse est
identique — tout l'îlot tombe. Rendre l'attaque plus lente ne change pas le
rayon d'explosion.

## Étape 2 — Le cycle d'enrôlement

Réponses attendues dans le tableau :

| Cas | Réponse | Message |
|---|---|---|
| Rejeu | 403 | `jeton deja utilise` |
| Jeton inconnu | 403 | `jeton inconnu` |
| Jeton expiré | 403 | `jeton expire` |

**Le jeton lu par-dessus l'épaule.** Celui qui l'utilise en premier obtient une
identité valide, et vous recevez `jeton deja utilise`. C'est désagréable mais
c'est le bon comportement : le système refuse la seconde demande au lieu de
donner deux identités au même secret. Et surtout, **vous le savez
immédiatement** — un vol de jeton ne passe pas inaperçu, contrairement à un vol
de clé partagée.

La bonne réaction est de révoquer l'identité créée et de frapper un jeton neuf.

**Le tag d'un device déjà enrôlé.** Rien. Le jeton qu'il porte est consommé.
C'est toute la propriété recherchée : le secret qui circule physiquement, collé
sur l'objet, à portée de n'importe qui, ne vaut plus rien dès qu'il a servi.

Insistez : c'est ce qui rend acceptable d'écrire un secret sur un tag NFC
accessible sans contact.

**HTTP sans TLS.** Le risque concret est double. Un tiers sur le réseau de
l'îlot peut lire le mot de passe attribué au moment où il transite ; et rien
n'empêche un faux service d'enrôlement de se faire passer pour le vrai et de
distribuer des identités qu'il contrôle.

Le second risque est le plus grave et le moins intuitif : l'authentification du
**serveur** compte autant que celle du client. En production : HTTPS avec
vérification du certificat serveur, certificat embarqué dans le firmware — et
c'est l'un des rares secrets qu'on accepte d'y mettre, parce qu'il est public
par nature.

Ici, le réseau est isolé et l'objectif est le cycle d'enrôlement. Dites-le
explicitement plutôt que de laisser croire que c'est une pratique acceptable.

**L'identifiant dérivé de la MAC.** Avantage : il est stable, le device le
connaît avant tout échange, et il permet de recouper ce que le service croit
avec ce que la carte affirme. Côté exploitation, on retrouve un objet physique
à partir d'une ligne de journal, ce qui n'a rien d'anecdotique.

Inconvénient : la MAC est diffusée en clair par la radio. L'identifiant est donc
prévisible et énumérable. Un attaquant sait quel compte viser — ce qui ne lui
donne pas le mot de passe, mais supprime une étape. Un identifiant aléatoire
dissocierait l'identité réseau de l'identité applicative.

**Le service accessible sans authentification.** Ce n'en est pas une faille, et
c'est la bonne réponse à défendre. Le service n'accorde rien sans un jeton
valide, à usage unique et périmable. L'authentification *est* le jeton. Exiger
un secret pour obtenir un secret ne ferait que déplacer le problème d'un cran.

Ce qu'il faut surveiller en revanche : un service joignable sans
authentification est exposé au déni de service et à l'énumération de jetons.
D'où l'intérêt d'un alphabet large et d'une durée de vie courte.

## Étape 3 — Le device s'enrôle

**Le jeton déjà utilisé.** Le refus arrive **après** l'association Wi-Fi. Le
device s'associe correctement, obtient une IP, présente le jeton, et c'est le
service qui refuse. L'ordre compte pour le diagnostic : un échec à
l'association et un échec à l'enrôlement ne se soignent pas au même endroit.

**Codes de raison.** Clé fausse : `raison 15`, échec du handshake WPA. SSID
faux : `raison 201`, point d'accès introuvable. Ce sont les deux seuls codes
que les étudiants ont besoin de reconnaître, et ils couvrent la quasi-totalité
des erreurs de saisie.

**Passerelle éteinte.** Le device tente de s'associer pendant 30 secondes,
échoue, le signale, puis ouvre une fenêtre de 30 secondes pendant laquelle on
peut lui présenter un nouveau tag. Puis il recommence, indéfiniment. Il
**n'efface jamais** son identité.

C'est le point de conception à faire discuter. Un device qui se réinitialiserait
après quelques échecs serait plus « pratique » — jusqu'au matin où une
passerelle redémarre et où tout l'îlot repart vierge d'un seul coup. La
disponibilité de l'infrastructure ne doit jamais décider de l'identité des
objets.

**SSID et clé en mémoire non volatile.** Le service d'enrôlement ne les connaît
pas : ils viennent du tag. Mais sans eux en mémoire, le device ne saurait plus
se réassocier au redémarrage et il faudrait lui représenter un tag à chaque
allumage. Ce ne serait plus du provisioning, ce serait de la configuration.

C'est exactement la différence que l'étape fait constater par le redémarrage.

**La coupure entre la réponse et l'écriture.** Le jeton est consommé côté
passerelle, le device n'a rien gardé. Il redémarre vierge, et rejouer le même
jeton donnera `jeton deja utilise` — un message juste mais déroutant. Il faut
en frapper un neuf.

Le code traite ce cas à deux endroits, et c'est ce qu'on cherche à faire
trouver : `ilot_provisioning.c` le dit explicitement dans son message d'erreur,
et `ilot_identite_charger()` refuse une identité partielle plutôt que de
démarrer sur une configuration bancale.

Question d'ouverture si le groupe est en avance : comment rendre l'opération
atomique de bout en bout ? Réponse : on ne peut pas complètement, mais on peut
ajouter une confirmation du device au service, qui ne consommerait
définitivement le jeton qu'après accusé de réception.

## Étape 4 — Isolation

**Ce que peut encore faire un device compromis.** Publier de fausses mesures
sous sa propre identité — donc fausser les moyennes, déclencher des alertes,
masquer un incident réel. Saturer le broker par un débit excessif. Et refuser
les commandes qu'il reçoit, en restant connecté pour ne pas déclencher
l'alerte de présence.

L'ACL limite le rayon d'action, elle ne rend pas un device inoffensif. Bonne
transition vers le chantier supervision : détecter un device qui ment est un
problème de données, pas de contrôle d'accès.

**Détecter l'usurpation.** Les refus d'ACL ne sont visibles que dans le journal
du broker. Il faut donc les collecter : faire lire `/var/log/mosquitto/mosquitto.log`
par un agent, ou configurer mosquitto pour qu'il publie ses événements. Un
device qui génère des `Denied PUBLISH` est soit mal configuré, soit en train de
tenter quelque chose — les deux méritent une alerte.

C'est un bon exemple à garder pour le chantier 3 : une métrique qui n'existe
que dans un fichier texte n'existe pas pour la supervision.

**Le compte `bridge`.** Il lui faut `readwrite #` parce qu'il doit relayer tout
ce qui passe, sans savoir à l'avance quels devices existent. Si la passerelle
est compromise, l'attaquant obtient ce compte et peut lire et injecter
n'importe quoi sur son îlot — et, puisque le broker central n'impose rien,
publier sous le préfixe d'un **autre** îlot.

L'amélioration attendue : donner au broker central son propre fichier de mots
de passe, avec un compte par îlot restreint à `ilot<N>/#`. La passerelle
compromise ne pourrait alors mentir que sur elle-même. Excellente question
d'examen.

**Le device muet depuis trois jours.** Quatre causes et leur point de contrôle :

| Cause | Où regarder d'abord |
|---|---|
| Hors tension ou planté | `st/<id>` retenu — dit `offline` si le Last Will a joué |
| Hors de portée radio | `iw dev wlan0 station dump` sur la passerelle |
| Identifiants révoqués ou invalides | journal du broker, refus de connexion |
| Publications refusées par l'ACL | `grep -a denied` dans le journal du broker |

Les deux dernières sont celles que personne ne pense à vérifier, et ce sont
celles que ce chantier apprend à voir.

**Un topic de diagnostic lisible par tous.** Techniquement : ajouter
`topic read diag/#` à chaque device et `topic write diag/<id>` à l'émetteur.

Souhaitable ? Non, dans la plupart des cas. Cela crée un canal latéral entre
devices, qui n'a aucune raison d'exister dans une architecture où tout remonte
au centre. Un device compromis s'en servirait pour cartographier ses voisins.
Le diagnostic doit remonter, pas circuler.

## Étape 5 — Révocation

**Mesuré au banc le 20 décembre, sur mosquitto 2.0.21 : onze secondes.** La
session ouverte est coupée, puis le device enchaîne des tentatives de
reconnexion toutes les quinze secondes, chacune refusée par `CONNACK (0, 5)`.

```
...109: Received PUBLISH from dev-038d3c      <- derniere mesure
...112: Client dev-038d3c disconnected.
...127: Sending CONNACK to dev-038d3c (0, 5)
...127: Client dev-038d3c disconnected, not authorised.
```

:::warning[Cette page affirmait le contraire jusqu'au 20 décembre]
J'avais écrit que la session restait ouverte indéfiniment, en raisonnant
depuis le protocole : MQTT n'exige une vérification des droits qu'à la
connexion. C'est vrai du protocole, et faux de mosquitto 2.0, qui réévalue
les clients connectés au rechargement et expulse ceux dont les identifiants
ont disparu.

Le banc a tranché contre la déduction. C'est précisément la leçon à faire
passer, et elle vaut mieux que celle que j'avais prévue.
:::

**Ce que les étudiants doivent emporter** n'est donc pas un chiffre mais une
méthode : le délai de révocation est une propriété du broker, de sa version et
de sa configuration — pas du protocole. Une version antérieure de mosquitto
laissait la session vivre ; un autre broker peut le faire encore. La seule
réponse défendable à « en combien de temps ce device cessera-t-il d'émettre »
est celle qu'on a mesurée sur son propre système.

Si un binôme affirme un délai sans avoir lu le journal du broker, faites-le
relire. C'est le même réflexe que l'étape 4 : ce qui n'est pas tracé n'est pas
constaté.

**Pour un broker qui ne couperait pas** — la question 1 — les réponses
attendues : `systemctl restart mosquitto`, avec son effet de bord majeur,
puisque toutes les sessions de l'îlot tombent et que la supervision voit une
panne générale là où il y avait un device à exclure. Ou, proprement, le
greffon *dynamic security* de mosquitto, qui déconnecte un client nommément.
Hors périmètre du cours, mais ça montre que le problème a une solution.

**Les identifiants extraits de la mémoire.** L'attaquant peut se connecter sous
l'identité du device volé, depuis n'importe où sur le réseau de l'îlot, tant
que le compte existe. D'où l'intérêt de révoquer dès la constatation du vol, et
non d'attendre.

À souligner : la mémoire non volatile n'est pas un coffre-fort. C'est ce que
résoudrait un élément sécurisé, où la clé ne sort jamais du composant.

**L'ACL oubliée au nettoyage.** Au réenrôlement du même device, une seconde
strophe `user dev-xxxxxx` s'ajouterait à la première. Le fichier deviendrait
progressivement illisible, et plus personne ne saurait dire qui a le droit de
publier quoi. L'implémentation réécrit donc la strophe au lieu de l'ajouter —
c'est visible dans `creer_identifiants()`.

Le cas se produit vraiment en séance : un étudiant qui tape `oublier` puis
réenrôle passe par là sans le savoir.

**Classement par gravité.** L'ordre attendu, et surtout sa justification :

1. **La clé WPA.** Partagée par tout l'îlot. La changer impose de reprovisionner
   chaque device. Coût de rotation maximal, rayon maximal.
2. **Le mot de passe d'un device.** Un seul objet, révocable individuellement en
   une commande. Rayon limité, rotation triviale.
3. **Le jeton d'enrôlement.** À usage unique et périmable. Sans valeur une fois
   consommé.

Le point à faire passer : la gravité d'une fuite ne se mesure pas à
l'impression de confidentialité du secret, mais au rayon d'explosion et au coût
de sa rotation. Un étudiant qui classe le mot de passe du device en premier
« parce que c'est un mot de passe » n'a pas encore fait ce raisonnement.

## Pannes rencontrées pendant la validation

Toutes ont réellement eu lieu. Elles sont dans la page *Pièges connus* côté
étudiant, mais voici ce qu'elles coûtent en séance.

**Le filtrage au-dessus du pare-feu Windows.** Une suite de sécurité grand
public — Norton en l'occurrence — bloque l'entrant indépendamment du pare-feu
Windows. Couper celui de Windows ne change rien, poser une règle Windows non
plus. C'est l'impasse la plus coûteuse : comptez une heure si personne ne
connaît le piège.

Pire, son réglage de confiance réseau **ne survit pas à une coupure du lien
Ethernet**, parce qu'un réseau sans passerelle par défaut n'a pas d'identité
stable. Éteindre la passerelle à la pause suffit à tout rejouer l'après-midi.

Faites poser une règle de trafic en début de séance, pas un réglage de
confiance.

**Les refus d'ACL invisibles.** Mosquitto ne les trace qu'en niveau debug. Sans
`log_type all`, l'étape 4 est purement et simplement indémontrable.
L'installeur pose la ligne ; si vous avez des passerelles configurées avant,
vérifiez.

**Le journal du broker n'est pas dans journalctl.** Réflexe acquis au chantier
0 et faux ici. Prévoyez de le dire au tableau, deux fois.

**L'horloge de la passerelle — et ce n'est pas un détail de confort.**

Le Raspberry Pi n'a pas d'horloge temps réel, et sans route par défaut il ne
synchronise plus. Observé le 20 décembre : la passerelle affichait le **16
août**, exactement la même date que la semaine précédente. Systemd restaure au
démarrage l'horodatage de son fichier d'ancrage, figé à la dernière
synchronisation NTP réelle, et la machine ne compte ensuite que son temps sous
tension.

Conséquence directe, constatée en séance : **un jeton frappé une semaine plus
tôt affichait 67 minutes restantes sur une validité de 60.** L'horloge avait
reculé. Un jeton périmé redevient valide, et l'expiration — l'un des trois
refus qu'on enseigne à l'étape 2 — cesse de fonctionner.

Le RTC n'est donc pas un confort de corrélation de journaux : c'est un
prérequis du chantier. La procédure de début de séance figure dans le
[runbook](./runbook) ; faites-la **avant** d'allumer les devices, sous peine de
déconnecter toute la flotte d'un bond d'horloge.
