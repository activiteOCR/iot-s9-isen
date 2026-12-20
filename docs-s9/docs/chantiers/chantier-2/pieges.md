---
id: pieges
title: Pièges connus
sidebar_position: 8
---

# Pièges connus

Tous ont été rencontrés pendant la validation du chantier. Aucun n'est
théorique.

## `jeton inconnu` alors que je l'ai bien recopié

Vérifiez que vous l'avez recopié **en entier**. Un double-clic dans un
terminal sélectionne mot par mot et s'arrête à certains caractères : un jeton
coupé en deux donne un refus parfaitement trompeur.

La casse, les espaces et les tirets sont ignorés à la réception. La longueur,
non.

## Le moniteur n'affiche plus rien, la carte a l'air plantée

Avez-vous cliqué dans la fenêtre PowerShell ? Le mode **sélection rapide** de
la console Windows gèle l'affichage dès qu'on sélectionne du texte, et ne le
libère qu'à l'appui sur `Échap`.

La carte, elle, n'a jamais cessé de parler. Appuyez sur `Échap`.

C'est le faux diagnostic le plus courant de la séance, et il coûte d'autant
plus cher qu'on en déduit généralement que la carte a planté.

## Je tape `provision` et il ne se passe rien

Vous êtes branché sur le connecteur **UART** au lieu de **USB**. Les journaux
s'affichent dans les deux cas — la console secondaire les recopie — mais elle
ne fonctionne qu'en sortie. Ce que vous tapez n'atteint personne, et aucun
message ne vous le dit.

Débranchez, rebranchez sur l'autre connecteur, retrouvez le nouveau numéro de
port.

## Mon device du chantier 1 ne se connecte plus

C'est voulu, et c'est l'étape 2. Depuis `install-provisioning.sh`, le broker
refuse les connexions anonymes. Le firmware v1 ne présente aucun identifiant :
il ne reviendra pas. Enrôlez la carte avec le firmware v2.

## `Connection Refused: not authorised` sur mes propres commandes

Vos `mosquitto_sub` de diagnostic sont soumis à la même règle que les devices.
Utilisez le compte `admin` créé par l'installeur :

```bash
mosquitto_sub -h localhost -u admin -P '<mdp>' -t '#' -v
```

Si vous avez perdu ce mot de passe, il est haché et irrécupérable. Posez-en un
nouveau :

```bash
sudo mosquitto_passwd -b /etc/mosquitto/devices.passwd admin <nouveau>
sudo systemctl reload mosquitto
```

## `journalctl -u mosquitto` ne montre rien

Normal. La configuration Debian écrit dans un fichier :

```bash
sudo tail -f /var/log/mosquitto/mosquitto.log
```

Le broker de votre poste, lui, journalise sur la sortie standard du conteneur
(`docker compose logs mosquitto`). Deux brokers, deux endroits.

## `grep: fichier binaire correspondant`

Le journal du broker contient des octets non textuels venus d'une charge
utile. Ajoutez `-a` :

```bash
sudo grep -a -i denied /var/log/mosquitto/mosquitto.log
```

## Un jeton périmé depuis des jours est accepté

Regardez l'heure de la passerelle :

```bash
date
```

Le Raspberry Pi n'a pas d'horloge temps réel, et sans route par défaut il ne
se resynchronise jamais. La sienne peut avoir des mois de retard, et surtout
**reculer** d'une extinction à l'autre — auquel cas `mint-token --liste`
affiche des jetons avec plus de temps restant qu'ils n'en ont jamais eu.

L'expiration se calcule sur cette horloge. Signalez-le à votre enseignant
plutôt que de chercher un défaut dans le service d'enrôlement.

## Toute ma flotte s'est déconnectée d'un coup

Quelqu'un vient-il de régler l'heure de la passerelle ? Un bond d'horloge fait
expirer instantanément le keepalive de tous les clients MQTT, et le broker les
déconnecte en bloc.

Les devices se reconnectent seuls dans les quinze secondes. Ce n'est pas une
panne, c'est une conséquence — mais sans le lien, on cherche longtemps.

## Mes publications disparaissent sans erreur

Relisez l'[étape 4](./isolation). Vous publiez probablement sous un topic que
votre ACL n'autorise pas. MQTT ne prévient jamais le publieur.

## La télémétrie arrive par à-coups, avec des trous réguliers

Regardez les valeurs d'`uptime` : si elles avancent par pas de 5 mais qu'il en
manque deux ou trois à intervalle régulier, le pont MQTT se reconnecte en
boucle.

Sur la passerelle :

```bash
sudo grep -a -i bridge /var/log/mosquitto/mosquitto.log | tail -20
```

Un cycle `Connecting bridge (step 1)` qui se répète toutes les 70 secondes
sans `CONNACK` signifie que votre poste ne répond pas. Voir ci-dessous.

## Mon poste ne répond plus du tout à la passerelle

Le symptôme : le `ping` et le port 1883 ne passent plus depuis la Pi, alors
que l'inverse fonctionne.

La liaison Ethernet entre votre poste et la passerelle n'a **pas de passerelle
par défaut** — c'est voulu, pour que votre Internet continue de passer par le
Wi-Fi. Mais Windows identifie un réseau en interrogeant sa passerelle : sans
elle, il le classe « Réseau non identifié » et le traite comme public, donc
bloque tout entrant.

Deux filtrages à traiter **séparément**, et le premier ne dit rien au second :

**Windows.** Règle entrante explicite, dans une console administrateur :

```powershell
New-NetFirewallRule -DisplayName "MQTT ilot 1883" -Direction Inbound `
  -Protocol TCP -LocalPort 1883 -RemoteAddress 10.10.<N>.0/24 `
  -Action Allow -Profile Any
```

**Votre suite de sécurité.** Norton, Avast, McAfee et les autres embarquent
leur propre pare-feu, indépendant de celui de Windows. Couper celui de Windows
ne les touche pas — et c'est l'impasse de diagnostic la plus coûteuse de ce
cours.

Chez Norton : *Pare-feu* → onglet *Réseau* → passer « Réseau non identifié »
de **Public** à **Privé**.

:::warning[Ce réglage ne survit pas à une coupure du lien]
Un réseau non identifié n'a pas d'identité stable. Éteignez la passerelle,
rallumez-la, et la suite de sécurité le traite comme un réseau neuf avec son
défaut : bloqué.

Pour que ça tienne, posez une **règle de trafic** — elle est globale et ne
dépend d'aucune classification : autoriser l'entrant TCP 1883 depuis
`10.10.<N>.0/24`.
:::

## Méthode, quand rien ne passe

L'ordre dans lequel chercher, parce que chaque étape élimine une couche :

1. `ip neigh show <ip_du_poste>` sur la Pi — si c'est `REACHABLE`, les trames
   traversent le câble et la couche 2 est hors de cause.
2. `timeout 5 bash -c '</dev/tcp/<ip>/1883'` — un refus immédiat et un silence
   prolongé ne veulent pas dire la même chose. Le silence, c'est un paquet
   jeté ; le refus, c'est que personne n'écoute.
3. Côté poste, le broker voit-il seulement arriver la connexion ? Si oui, le
   problème est applicatif. Si non, il est en dessous.

Ne posez pas de règle de pare-feu avant d'avoir fait ces trois vérifications.
Empiler des autorisations sur un problème mal identifié fait perdre plus de
temps que le diagnostic lui-même.
