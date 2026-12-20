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

:::tip[Ce qu'il faut relever]
L'heure exacte de la dernière mesure reçue. Ne la prédisez pas — chronométrez.
:::

Puis regardez le journal du broker, qui dira ce qui s'est réellement passé :

```bash
sudo grep -a "dev-xxxxxx" /var/log/mosquitto/mosquitto.log | tail -20
```

## Ce que vous venez de voir

Vous devriez trouver ceci : une dernière publication acceptée, puis
`Client dev-xxxxxx disconnected`, puis une tentative de reconnexion toutes
les quinze secondes, chacune refusée par un `CONNACK (0, 5)`.

Autrement dit, **mosquitto a coupé la session ouverte**. Il ne s'est pas
contenté de relire son fichier de mots de passe : il a réévalué les clients
déjà connectés et expulsé ceux dont les identifiants avaient disparu.

C'est une bonne nouvelle d'exploitation. Mais la conclusion à en tirer n'est
pas « la révocation est immédiate ».

:::danger[Ce comportement n'est pas garanti par MQTT]
Le protocole exige seulement que les droits soient vérifiés **à la
connexion**. Rien ne demande à un broker de réexaminer une session déjà
établie. Mosquitto 2.0 le fait ; une version antérieure ne le faisait pas, et
un autre broker peut très bien laisser un device révoqué publier pendant des
semaines — jusqu'à ce qu'il redémarre, perde la radio, ou jamais.

La seule formulation honnête est donc : **le délai de révocation est une
propriété de votre broker, de sa version et de sa configuration, et il se
mesure.** Un exploitant qui le suppose se trompe dans un sens ou dans
l'autre.
:::

Ce n'est pas une subtilité d'école. Le jour où vous devrez répondre « en
combien de temps ce device compromis cessera-t-il d'émettre ? », la réponse
ne se lira dans aucune spécification.

## Au redémarrage, ou à la reconnexion suivante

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
- ce qui a provoqué cet arrêt, établi par le journal du broker et non supposé ;
- pour une flotte de 10 000 devices dont un est compromis, ce que vous feriez
  en plus de la révocation, et pourquoi.

## Questions

1. Le protocole MQTT n'obligeait pas mosquitto à couper cette session. Pourquoi
   le fait-il quand même ? Et comment vous y prendriez-vous pour obtenir le
   même résultat sur un broker qui ne le ferait pas ?

2. Un attaquant qui a volé un device récupère ses identifiants dans la mémoire
   non volatile. Que peut-il faire avec, et jusqu'à quand ?

3. Après révocation, la strophe ACL du device est retirée. Si vous aviez
   oublié ce nettoyage, que se passerait-il au réenrôlement du même device ?

4. Vous découvrez que vos identifiants transitent en clair sur le réseau de
   l'îlot — MQTT sans TLS. Classez par ordre de gravité : le mot de passe du
   device, le jeton d'enrôlement, la clé WPA. Justifiez l'ordre.
