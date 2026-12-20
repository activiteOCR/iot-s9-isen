---
id: alerte
title: 4. Écrire une alerte, et la faire sonner
sidebar_position: 6
---

# Écrire une alerte, et la faire sonner

**50 minutes.** Un tableau de bord suppose que quelqu'un regarde. Une alerte
ne le suppose pas.

## D'abord : où va-t-elle ?

C'est la question qu'on oublie, et elle décide du reste. Une alerte qui
n'arrive nulle part est un panneau qui change de couleur.

Pas de messagerie en salle, pas de Slack. On utilisera ce qu'on a déjà : le
serveur web de votre passerelle, celui qui sert les firmwares au chantier 4.
Il expose un point d'entrée prévu pour ça, qui accepte une requête et
l'inscrit dans son journal.

Vérifiez-le d'abord à la main, depuis le laptop :

```bash
curl -s -o /dev/null -w "%{http_code}\n" -X POST -d essai http://10.10.N.1:8080/alerte
```

`204` attendu. Et sur la passerelle, la trace :

```bash
sudo tail -n 3 /var/log/nginx/access.log
```

Remplacez `N` par le numéro de votre îlot. Notez au passage que la
notification voyage du laptop **vers** la passerelle : c'est le sens inverse
de la télémétrie, et il n'y a aucune raison qu'il fonctionne tout seul tant
qu'on ne l'a pas essayé.

### Déclarer le canal dans Grafana

*Alerting* → *Contact points* → *Add contact point* :

```text
Name          passerelle
Integration   Webhook
URL           http://10.10.N.1:8080/alerte
```

Enregistrez, puis utilisez le bouton **Test**. Une ligne de plus dans le
journal de nginx, avec cette fois `Grafana` comme agent.

:::info[Ce que ce canal ne fait pas]
nginx enregistre l'heure et le fait qu'une alerte est arrivée. **Pas son
contenu.** Pour savoir laquelle a sonné, il faut retourner au tableau de bord.

C'est volontaire. Une notification sans contexte vous renvoie à l'écran que
vous ne regardiez pas — et c'est exactement ce dont se plaignent les gens
d'astreinte quand leur outillage est mal fait. Autant l'avoir ressenti une
fois.
:::

## La règle

*Alerting* → *Alert rules* → *New alert rule*. Nom : `Device muet`.

En requête A, la requête de silence de l'étape 2, avec une différence que
vous allez découvrir à vos dépens si vous l'omettez :

```
from(bucket: "iot")
  |> range(start: -6h)
  |> filter(fn: (r) => r._measurement == "telemetrie")
  |> group(columns: ["ilot", "device"])
  |> last()
  |> map(fn: (r) => ({ r with _value: (float(v: int(v: now())) - float(v: int(v: r._time))) / 1000000000.0 }))
  |> keep(columns: ["_time", "ilot", "device", "_value"])
```

Grafana ajoute deux expressions : un **Reduce**, à laisser sur `Last`, et un
**Threshold**, à régler sur `IS ABOVE 60`.

Puis le comportement d'évaluation : nouveau dossier `Ilot`, nouveau groupe
`1m` avec un intervalle d'une minute, et une *pending period* à `0s` pour
cette première version.

Enfin, le point de contact `passerelle`.

## Éprouver sans rien débrancher

Avant d'enregistrer, cliquez **Preview**.

Grafana évalue la règle à blanc et affiche le résultat de chaque étape avec
ses étiquettes. C'est l'outil qui vous évitera de passer la séance à
débrancher du matériel et à attendre trois minutes pour découvrir une faute
de frappe.

Regardez les étiquettes affichées sous le Reduce et sous le Threshold. Vous
devez y lire votre `device` et votre `ilot`.

:::danger[Si les étiquettes ont disparu]
Retirez `_time` de la dernière ligne et refaites un Preview. La règle
continue de fonctionner, le seuil se déclenche correctement — mais
l'instance d'alerte ne porte plus que son propre nom.

Autrement dit : **l'alerte sonne sans dire quel device s'est tu.** Sur un
objet au banc, personne ne le remarque. Sur quinze objets en salle, la
notification devient inutilisable.

Remettez `_time`, et retenez le symptôme. Une alerte qui ne nomme pas son
sujet est une alerte à réécrire.
:::

Enregistrez.

## La faire sonner

Notez l'heure, et débranchez votre device.

```bash
date +%T
```

Trois endroits à surveiller, et un chronomètre :

- *Alerting* → *Alert rules* : l'état passe de `Normal` à `Firing`, et
  l'instance affiche vos étiquettes ;
- le journal nginx de la passerelle : un `POST /alerte` non sollicité ;
- le tableau de bord : la table vire au rouge.

Rebranchez ensuite, et continuez à regarder le journal de la passerelle
pendant cinq bonnes minutes.

## Vos trois délais

Remplissez ce tableau avec **vos** mesures.

| Instant | Événement |
|---|---|
| | câble retiré |
| | instance d'alerte créée |
| | premier `POST /alerte` |
| | device rebranché, règle en `Normal` |
| | `POST /alerte` de résolution |

Puis déduisez-en trois nombres :

1. **Le délai de détection** — du geste physique à la notification. C'est la
   réponse à « vous détectez une panne en combien de temps ? », et c'est un
   engagement qu'on prend devant un client.
2. **Le `group_wait`** — de la création de l'instance au premier envoi.
3. **Le `group_interval`** — l'écart entre deux envois du même groupe.

:::warning[Regardez bien à partir de quand se compte le troisième]
Il serait naturel de penser que la notification de résolution part un
intervalle après le retour à la normale.

Vérifiez-le sur vos propres chiffres avant de le croire. La réponse change la
façon dont on dimensionne une astreinte, et elle n'est pas celle qu'on
attend.
:::

Trois réglages fabriquent le premier nombre : le seuil, l'intervalle
d'évaluation, la *pending period*. Sachez dire lequel tourner, et dans quel
sens.

## Le livrable

Une capture de l'alerte en état `Firing` montrant les étiquettes du device,
l'extrait du journal nginx avec les deux `POST`, et votre tableau de délais
complété.

## Questions

1. Votre délai de détection est de quelques minutes. Un client en demande
   trente secondes. Quels réglages touchez-vous, et que coûtent-ils ?

2. La *pending period* est à zéro. Décrivez une situation où ce réglage
   produit une alerte qui n'aurait pas dû partir, et dites quelle valeur vous
   mettriez.

3. Grafana notifie aussi les résolutions. Dans quel cas est-ce indispensable,
   et dans quel cas est-ce une nuisance ?

4. Votre règle est enregistrée dans Grafana, donc dans un volume Docker. Que
   se passe-t-il si votre collègue réinstalle la pile sur sa machine ? Et que
   faudrait-il pour que la règle le suive ?
