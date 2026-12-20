---
id: pieges
title: Pièges connus
sidebar_position: 8
---

# Pièges connus

Tous rencontrés pour de vrai pendant la mise au point de ce chantier. Lisez-les
avant d'appeler.

## Votre pile ne tourne pas depuis le dépôt

Le symptôme : le tableau de bord **Flotte de l'îlot** n'apparaît pas, ou vos
correctifs ne changent rien, alors que `git pull` dit bien avoir téléchargé
quelque chose.

La cause : vous avez recopié `ilot-s9-laptop` ailleurs — souvent « pour ne pas
abîmer le dépôt » — et c'est cette copie qui tourne. Elle ne recevra jamais
rien.

```bash
docker compose ls
```

La colonne `CONFIG FILES` dit la vérité. Si elle ne pointe pas dans votre
clone, arrêtez la pile depuis le dossier qu'elle indique (`docker compose
down`, qui conserve les volumes), et relancez-la depuis le dépôt. Les données
suivent tant que le dossier porte le même nom, car c'est de lui que Docker
Compose tire le nom du projet.

Les fichiers de configuration sont montés en lecture seule dans les
conteneurs : la pile ne peut pas abîmer le dépôt.

## Le tableau de bord ne se recharge pas après un `git pull`

Grafana relit le dossier des tableaux de bord toutes les trente secondes,
mais ne remplace un tableau de bord provisionné que s'il juge le fichier plus
récent. Un `git pull` ne garantit pas toujours ce qu'il attend.

```bash
docker compose restart grafana
```

## `No data`, avec ou sans triangle rouge

Deux pannes différentes, et la distinction tient à un détail d'affichage.

**`No data` seul** : la requête a fonctionné et n'a rien trouvé. Votre device
ne publie pas, ou la plage de temps du tableau de bord ne couvre pas la
période où il publiait.

**`No data` avec un triangle rouge dans l'en-tête** : la requête a échoué.
Survolez le triangle pour lire l'erreur. C'est presque toujours une faute de
syntaxe Flux.

## Votre alerte sonne sans dire quel device

L'instance d'alerte ne porte que `alertname` et `grafana_folder`, pas de
`device` ni d'`ilot`.

Cause : votre requête se termine par un `keep` qui ne conserve pas `_time`.
Sans colonne temporelle, Grafana ne reconnaît plus une série temporelle et
perd ses étiquettes au passage.

```
|> keep(columns: ["_time", "ilot", "device", "_value"])
```

Le bouton **Preview** de l'éditeur de règle montre les étiquettes à chaque
étape. Utilisez-le plutôt que de débrancher du matériel pour vérifier.

## La règle refuse de s'enregistrer, ou le point de contact est introuvable

Le menu déroulant des points de contact ne se rafraîchit pas tout seul. Si
vous venez de créer `passerelle` dans un autre onglet, cliquez la petite
flèche de rafraîchissement à droite du menu.

Et si vous avez utilisé le bouton **Test** du point de contact : il travaille
sur les valeurs du formulaire, il n'enregistre rien. Pensez à **Save contact
point**.

## PowerShell mange les guillemets de vos requêtes Flux

Sur Windows, ceci échoue avec un `undefined identifier iot` :

```powershell
docker compose exec influxdb influx query 'from(bucket:"iot") ...'
```

PowerShell 5.1 retire les guillemets internes avant de passer la commande au
conteneur. Le plus simple est de ne pas lutter : faites vos requêtes dans
*Explore*, qui est de toute façon l'outil de ce chantier.

## Deux choses s'appellent « token »

Le jeton d'enrôlement du chantier 2 et le jeton d'API d'InfluxDB n'ont rien à
voir. Coller le premier là où le second est attendu donne un `401
Unauthorized` parfaitement opaque.

Le jeton InfluxDB est dans `docker-compose.yml`, sous
`DOCKER_INFLUXDB_INIT_ADMIN_TOKEN`.

## La notification part en retard, et pas de là où vous croyez

Les notifications ne sont pas envoyées au moment du changement d'état. Elles
passent par la politique de notification, qui les regroupe : un délai avant
le premier envoi d'un groupe, puis un intervalle minimal avant tout envoi
suivant pour ce même groupe.

Conséquence mesurée sur ce banc : une alerte résolue à 18:00:50 n'a été
notifiée qu'à 18:03:27. Ce n'est pas une panne, c'est le fonctionnement
normal — et il faut le connaître avant de brancher ce canal sur quelque
chose que quelqu'un lit vraiment.

## Plus rien n'arrive sur le laptop, sans explication

Si votre poste tourne sous Windows avec une suite de sécurité tierce — Norton
et ses équivalents — sachez qu'elle filtre indépendamment du pare-feu
Windows. Désactiver le pare-feu Windows ne change donc rien.

Le lien Ethernet vers la passerelle n'a pas de passerelle par défaut, par
conception. Il n'a donc pas d'identité réseau stable, et ces logiciels le
reclassent en réseau public — où tout est bloqué — à la moindre
réévaluation : un redémarrage, un câble débranché, une pile Docker relancée.

Le test qui tranche, depuis la passerelle :

```bash
timeout 5 bash -c '</dev/tcp/10.10.N.2/1883' && echo OUVERT || echo BLOQUE
```

`BLOQUE` avec un `docker compose ps` qui montre tout en `running` : regardez
du côté de votre antivirus avant de chercher ailleurs.

## L'horloge de la passerelle

Le Raspberry Pi n'a pas d'horloge sauvegardée. Coupé du réseau, il redémarre
sur une date qui peut être fausse de plusieurs mois.

Ce n'est pas un détail cosmétique : vos mesures de délai, les horodatages de
la base et la comparaison des journaux de la passerelle avec ceux du laptop
en dépendent tous. Votre enseignant règle l'horloge avant la séance ; si vous
voyez des dates incohérentes entre les deux machines, signalez-le plutôt que
de composer avec.
