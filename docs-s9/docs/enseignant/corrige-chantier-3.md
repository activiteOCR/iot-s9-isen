---
id: corrige-chantier-3
title: Corrigé — Chantier 3 (supervision)
sidebar_position: 6
---

# Corrigé — Chantier 3

Les mesures qui fondent ce chantier sont dans
[Banc — Chantier 3](./banc-chantier-3). Cette page donne les réponses
attendues et ce qui se passe réellement en séance.

## Minutage réel

| Étape | Annoncé | À prévoir |
|---|---|---|
| 1. Remonter la chaîne | 30 min | 25 min, sauf îlot dont le bridge est tombé |
| 2. Qui est vivant ? | 40 min | 45 min — l'attente du keepalive est incompressible |
| 3. Étendre le tableau de bord | 35 min | 40 min, c'est là que ça déborde |
| 4. Écrire une alerte | 50 min | 50 min si le Preview est utilisé, 70 sinon |
| 5. Ce qui ne doit pas sonner | 25 min | 20 min, c'est de la discussion |

L'étape 3 déborde parce que les étudiants découvrent l'éditeur de panneaux de
Grafana et veulent tout régler. Couper court : deux panneaux, une phrase
chacun, on avance.

L'étape 2 contient une attente réelle de deux à trois minutes pendant
l'expiration du keepalive. Prévoir de quoi l'occuper — c'est le bon moment
pour leur faire lire la requête de silence ligne à ligne.

## Ce qui échoue en vrai

**Le réflexe du débranchage.** Ils vont valider leur règle d'alerte en
débranchant la carte et en attendant trois minutes, à chaque itération.
Imposer le bouton **Preview** dès qu'on les voit faire : c'est la différence
entre cinquante minutes et soixante-dix.

**Le `keep` sans `_time`.** Beaucoup recopieront la requête de l'étape 2 sans
ajouter `_time`, puisque l'étape 2 ne l'avait pas. L'alerte sonnera
correctement et ils n'y verront rien. Le piège est volontaire et documenté
dans la page ; la plupart passeront à côté si on ne leur fait pas regarder
les étiquettes dans le Preview.

**Le point de contact introuvable.** Le menu déroulant de la règle ne se
rafraîchit pas tout seul après création du point de contact dans un autre
onglet. Attendez-vous à la question trois ou quatre fois.

**L'adresse de l'îlot.** `10.10.N.1` avec le bon `N`. Un îlot se trompera.

## Réponses — Étape 1, remonter la chaîne

**1. Deux îlots avec le même numéro.** Les deux flux arriveraient sous le même
préfixe `ilotN/`, et Telegraf les écrirait avec la même étiquette `ilot`. Si
les identifiants de device diffèrent — ce qui est le cas, ils dérivent de la
MAC — on verrait simplement deux fois plus de devices dans un îlot et aucun
dans l'autre. La panne est **silencieuse** : rien n'est en erreur, les
graphiques se remplissent, et seul un comptage révèle l'anomalie. C'est le
bon moment pour signaler que la plupart des pannes d'exploitation
ressemblent à ça.

**2. Distinguer Telegraf vivant de Telegraf mort.** Le faire émettre quelque
chose de périodique et observable. Telegraf dispose d'une entrée `internal`
qui publie ses propres métriques — nombre de points écrits, erreurs — qu'on
peut alors surveiller comme n'importe quelle série. La généralisation :
**tout maillon silencieux d'une chaîne doit être rendu bavard**, sinon son
silence est indistinguable du bon fonctionnement.

**3. Étage 1 répond, étage 2 non.** Trois causes plausibles :

| Cause | Ce qui la confirme |
|---|---|
| Le bridge n'est pas connecté | `grep -a bridge /var/log/mosquitto/mosquitto.log` sur la passerelle |
| Le laptop n'est pas joignable | `timeout 5 bash -c '</dev/tcp/10.10.N.2/1883'` depuis la passerelle |
| Le broker du laptop refuse le bridge | `docker compose logs mosquitto` côté laptop |

Un étudiant qui propose « le câble est débranché » a raison aussi et c'est la
première chose à vérifier. L'important est qu'il associe une commande à
chaque hypothèse.

## Réponses — Étape 2, qui est vivant

**1. Keepalive à dix secondes sur dix mille objets.** Deux raisons parmi
d'autres : la consommation — un objet sur batterie paie chaque réveil radio,
et un battement toutes les dix secondes peut diviser l'autonomie par un ordre
de grandeur ; et la charge sur le broker — dix mille clients à dix secondes
font mille messages par seconde de pur battement de cœur, avant toute donnée
utile. Accepter aussi : les faux positifs sur un réseau radio instable.

**2. Un device qui n'a jamais publié.** La requête ne le renvoie pas du tout.
Il n'existe pas pour la supervision. Ce n'est **pas** le comportement voulu :
un objet déployé qui n'a jamais parlé est précisément le cas qu'on veut
détecter — mauvais provisioning, mauvaise antenne, mort à l'arrivée. C'est la
même racine que le trou de l'étape 5, et les deux questions doivent se
rejoindre dans leur tête.

**3. Cinq secondes contre une heure.** Non, un seuil unique ne convient pas :
réglé pour le capteur horaire, il laisse passer deux heures de panne sur le
capteur rapide ; réglé pour le rapide, il alerte en permanence sur le lent.

La solution attendue : rendre le seuil fonction du device, soit par une
étiquette portée par la donnée — une période de publication déclarée —, soit
par plusieurs règles sur des familles de devices. Accepter aussi l'idée d'un
seuil relatif : alerter quand le silence dépasse trois fois l'intervalle
habituel du device, ce qui suppose de mesurer cet intervalle.

**4. Un message « je vais bien » périodique.** C'est strictement la même
chose, et c'est le point de la question. Un battement applicatif est de la
télémétrie comme une autre ; on mesurerait son absence exactement de la même
façon.

La différence est ailleurs : un objet qui ne publie de la donnée métier que
rarement — un compteur quotidien — a besoin d'un battement plus fréquent pour
être supervisable. On découple alors la cadence de supervision de la cadence
métier. C'est une décision de conception du produit, pas de la supervision,
et elle se prend avant la fabrication.

## Réponses — Étape 3, étendre le tableau de bord

**1. `5s` en dur sur une semaine de données.** Une semaine à cinq secondes
fait environ 120 000 points par série. InfluxDB les calcule, les transmet, et
le navigateur tente de les dessiner sur un millier de pixels. Selon la
machine : plusieurs secondes de chargement, un onglet qui se fige, ou une
erreur de dépassement. Le graphique final est identique à celui qu'on aurait
obtenu avec cent fois moins de points.

**2. `mean` sur l'uptime.** La dent de scie s'arrondit. Dans une fenêtre
d'agrégation qui contient le redémarrage, la moyenne entre une grande valeur
et zéro donne une valeur intermédiaire : au lieu d'une chute verticale, on
obtient une pente douce qui peut passer pour du bruit. Avec `last`, la
dernière valeur de la fenêtre est le zéro d'après redémarrage, et la chute
reste franche.

Règle générale : `mean` pour une grandeur physique qui fluctue, `last` pour
un compteur ou un état.

**3. Montrer les objets qui vont bien.** Pour : on voit la taille de la
flotte, on distingue « tout va bien » de « la supervision est morte », et
l'absence d'un objet attendu se remarque. Contre : à dix mille objets,
l'écran devient illisible et l'anomalie se noie dans le vert.

La réponse attendue à l'échelle : non, on n'affiche pas dix mille lignes. On
affiche **un compte** — tant de devices vus, tant attendus — et on ne
détaille que l'écart. Un bon tableau de bord de flotte tient dans un écran
quelle que soit la taille de la flotte.

## Réponses — Étape 4, l'alerte

**1. Trente secondes de détection.** Il faut agir sur les trois boutons :
seuil de silence abaissé, intervalle d'évaluation réduit, *pending period* à
zéro. Et le seuil de silence ne peut pas descendre sous la période de
publication du device — ce qui fait remonter la contrainte jusqu'au firmware.

Coûts : des faux positifs sur chaque hoquet radio, une charge d'évaluation
multipliée sur Grafana et InfluxDB, et une consommation accrue côté objets si
on a dû accélérer leur publication. Trente secondes de détection sur une
flotte sur batterie est une demande qu'on négocie, pas qu'on exécute.

**2. *Pending period* à zéro.** Un device qui perd le réseau quinze secondes
— une reconnexion Wi-Fi, un micro-coupure — franchit le seuil de soixante
secondes si sa publication s'interrompt assez longtemps, et déclenche une
notification pour un incident déjà résolu quand quelqu'un la lit.

Une valeur de une à cinq minutes est défendable. L'important est qu'ils
énoncent le compromis : la *pending period* s'ajoute intégralement au délai
de détection.

**3. Notifier les résolutions.** Indispensable quand la notification ouvre
quelque chose — un ticket, une astreinte, une procédure — car il faut pouvoir
le refermer automatiquement. Nuisance quand le canal est déjà saturé : sur
une flotte qui oscille, les résolutions doublent le volume sans apporter
d'information, et accélèrent la fatigue d'alerte.

**4. La règle vit dans un volume Docker.** Elle ne suit pas. Le collègue
réinstalle et n'a rien.

Ce qu'il faudrait : provisionner la règle par fichier, comme le tableau de
bord. Et c'est le bon moment pour leur dire pourquoi on ne l'a **pas** fait
ici — les ressources d'alerte provisionnées sont en lecture seule dans
l'interface, et ils n'auraient pas pu écrire la leur. En production, le
compromis s'inverse : on provisionne, et on assume que les règles se
modifient par le dépôt.

## Réponses — Étape 5, ce qui ne doit pas sonner

**1. RSSI, dégradation durable.** Ne pas comparer la valeur instantanée au
seuil, mais une valeur agrégée sur une fenêtre : la moyenne ou le maximum sur
dix ou quinze minutes. Combiné à une *pending period*, on exige que la
dégradation persiste avant de notifier.

La formulation la plus solide compare le device à lui-même : alerter sur une
baisse de quinze décibels par rapport à sa valeur habituelle plutôt que sur
un seuil absolu — un device correctement installé à −75 dBm est en bonne
santé, un device habituellement à −40 qui tombe à −60 est en train de bouger.

**2. Température hors plage.** Alerte **métier**. Elle ne dit rien sur la
santé du système : la chaîne fonctionne parfaitement, c'est le monde physique
qui a changé. Elle doit aller à la personne qui exploite le procédé —
responsable d'entrepôt, de production —, pas à celle qui exploite la flotte.

Les mélanger est une faute d'organisation classique : l'équipe technique
reçoit des alertes sur lesquelles elle ne peut rien, et finit par ignorer
celles qui la concernent.

**3. Une notification pour une panne générale.** C'est exactement le rôle du
regroupement dans la politique de notification : grouper par une étiquette
commune — l'îlot, ou rien du tout — plutôt que par device, pour que quinze
instances simultanées produisent une seule notification listant les quinze.

Réponse plus avancée, à valoriser : définir une alerte de plus haut niveau
— « plus aucun îlot ne publie » — et **inhiber** les alertes de device
lorsqu'elle est active. C'est le mécanisme d'inhibition d'Alertmanager, et
c'est ainsi qu'on évite qu'une panne de cœur de réseau génère dix mille
notifications.

## Ce qu'on peut laisser passer

Les îlots n'auront pas tous mesuré l'ancrage du `group_interval` : il faut
avoir observé deux envois et comparé les écarts. Ne pas le sanctionner, mais
le relever en séance de restitution — c'est un des deux ou trois faits qui
méritent de rester un an après le cours.

De même, l'hypothèse sur le *Last Will* non publié lors d'une fermeture par
le broker est **notre** hypothèse, pas une vérité établie. Un étudiant qui la
conteste, mesures à l'appui, a parfaitement raison de le faire et doit être
récompensé pour ça.
