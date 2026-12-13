---
id: revocation
title: 5. Révoquer
sidebar_position: 7
---

# Révoquer

**25 minutes.** Donner une identité est la partie facile. La reprendre est
celle qui compte le jour où ça tourne mal.

## La situation

Un de vos devices a été volé. Vous devez l'empêcher de publier, maintenant,
sans toucher aux autres. C'est précisément ce que la v1 ne permettait pas : la
clé était commune, la révoquer aurait mis tout l'îlot hors service.

## Mesurer, pas supposer

Ne révoquez pas tout de suite. Préparez d'abord l'observation, parce que ce
qui est intéressant ici est un **délai**, pas un état.

Dans une première session sur la passerelle, regardez le trafic du device
avec le compte `admin` :

```bash
mosquitto_sub -h localhost -u admin -P '<mdp_admin>' -t 'tel/#' -v
```

Dans une seconde session, notez l'heure et révoquez :

```bash
date +%T
sudo mint-token --revoquer dev-xxxxxx
```

:::tip[Vérification]
Regardez la première session. **La télémétrie continue d'arriver.**
:::

Mesurez combien de temps. Puis redémarrez la carte, et observez le moniteur.

## Ce que vous venez de voir

Mosquitto relit son fichier de mots de passe au rechargement, mais **ne coupe
pas les sessions déjà établies**. Un device révoqué reste connecté jusqu'à sa
prochaine déconnexion — qui peut venir dans une seconde ou dans trois
semaines, selon qu'il redémarre, perd la radio, ou rien du tout.

Ce n'est pas un défaut de mosquitto. C'est une propriété du modèle : une ACL
et un fichier de mots de passe sont consultés **à la connexion**, pas à chaque
message. Vous retrouverez exactement la même chose avec des certificats
clients, où la question des listes de révocation est un sujet à elle seule.

La bonne formulation n'est donc pas « le device est révoqué » mais « le device
ne pourra plus se reconnecter ». La nuance est tout le problème.

## Au redémarrage

```text
mqtt: AUTHENTIFICATION REFUSEE par le broker (code 5)
mqtt: device dev-xxxxxx : identifiants revoques, ou passerelle reinstallee
mqtt: le device NE se reprovisionne PAS tout seul — presenter un tag, ou taper `oublier`
```

Le firmware le dit et s'arrête là. Il serait tentant qu'il efface son identité
et reparte en provisioning tout seul : ce serait une erreur de conception
sérieuse. Une passerelle réinstallée un matin effacerait alors l'identité de
tous les devices de l'îlot d'un coup, et il faudrait les reprendre un par un,
carte en main.

Une révocation est une décision humaine. La réponse l'est aussi.

## Le livrable

Dix lignes, à rendre en fin de séance :

- le délai mesuré entre la révocation et l'arrêt effectif des publications ;
- ce qui a provoqué cet arrêt ;
- pour une flotte de 10 000 devices dont un est compromis, ce que vous feriez
  en plus de la révocation, et pourquoi.

## Questions

1. Comment forceriez-vous la déconnexion immédiate d'un device révoqué, avec
   les outils dont vous disposez sur la passerelle ? Quel est l'effet de bord ?

2. Un attaquant qui a volé un device récupère ses identifiants dans la mémoire
   non volatile. Que peut-il faire avec, et jusqu'à quand ?

3. Après révocation, la strophe ACL du device est retirée. Si vous aviez
   oublié ce nettoyage, que se passerait-il au réenrôlement du même device ?

4. Vous découvrez que vos identifiants transitent en clair sur le réseau de
   l'îlot — MQTT sans TLS. Classez par ordre de gravité : le mot de passe du
   device, le jeton d'enrôlement, la clé WPA. Justifiez l'ordre.
