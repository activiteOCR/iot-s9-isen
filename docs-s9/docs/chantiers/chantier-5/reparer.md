---
id: reparer
title: 3. Réparer sans effacer les preuves
sidebar_position: 5
---

# Réparer sans effacer les preuves

**25 minutes.** Deux objectifs qui se contredisent, et il faut les tenir tous
les deux.

## La tension

Rétablir le service le plus vite possible. Et comprendre ce qui s'est passé.

Le premier pousse à agir, le second à ne toucher à rien. En exploitation,
c'est l'arbitrage le plus fréquent et le plus mal fait : sous pression, on
rétablit, et deux jours plus tard personne n'est capable d'écrire ce qui
s'était passé parce que tout a été nettoyé.

La sortie est simple et presque toujours oubliée : **on copie avant de
corriger.**

## Figer l'état, en trois minutes

Avant le premier geste de réparation, mettez de côté ce qui va disparaître.
Ça coûte trois minutes et ça sauve le post-mortem.

Sur la passerelle :

```bash
mkdir -p ~/incident
cd ~/incident
sudo cp /etc/mosquitto/mosquitto.conf          .
sudo cp -r /etc/mosquitto/conf.d               .
sudo cp /etc/mosquitto/devices.acl             .
sudo cp /var/log/mosquitto/mosquitto.log       .
date +%F_%T > heure-de-la-copie.txt
```

Côté poste, exportez la fenêtre de données qui couvre l'incident depuis
Grafana, ou faites-en des captures. Les courbes d'aujourd'hui resteront dans
InfluxDB, mais une capture datée vaut mieux qu'une requête à refaire sous
pression en soutenance.

:::tip[Ce qu'on regrette toujours de ne pas avoir]
L'état du fichier de configuration **avant** correction, et le journal
**avant** rotation ou redémarrage.

Les deux disparaissent au premier geste de réparation, et ce sont
exactement les deux pièces qu'on vous demandera.
:::

## Réparer

Un seul changement, annoncé, noté, puis observé.

Et une question à se poser avant de le faire : **est-ce que je répare la
cause, ou est-ce que je fais disparaître le symptôme ?** Les deux sont
parfois légitimes — on rétablit d'abord, on corrige ensuite — mais il faut
savoir laquelle des deux on vient de faire, et l'écrire.

Rappel des règles du jeu : pas de réinstallation, pas de reflashage, pas de
retour en arrière global. Si votre seule idée de réparation est l'une de ces
trois, c'est que le diagnostic n'est pas fini.

## Vérifier que c'est vraiment réparé

« Ça remarche » n'est pas une vérification. Deux niveaux, et il faut les
deux.

**Le service est rétabli** : la donnée arrive de nouveau, bout en bout, et
vous l'avez constaté sur le tableau de bord et non déduit du fait que la
commande n'a pas renvoyé d'erreur.

**L'état d'alerte est revenu à la normale**, et la notification de
résolution est partie. C'est le moment de vérifier que votre chaîne du
chantier 3 fonctionne dans les deux sens : une supervision qui sait dire que
ça va mal mais pas que ça va bien est à moitié faite.

Notez l'heure du rétablissement. Elle est aussi importante que celle du
début : la différence entre les deux est la durée de l'incident, et c'est le
premier chiffre que lira quelqu'un qui ouvre votre post-mortem.

## Et si vous n'avez pas trouvé

Ça arrive, y compris à des équipes compétentes, et ce n'est pas éliminatoire.

Dans ce cas, ne passez pas les soixante dernières minutes à chercher encore.
Écrivez le post-mortem de ce que vous avez établi : la chronologie, le
périmètre, ce que vous avez écarté et sur quelle preuve, vos hypothèses
restantes et ce qu'il aurait fallu pour les départager.

Un post-mortem honnête d'un incident non résolu est un document utile. Un
post-mortem qui affirme une cause que rien n'étaye ne l'est pas, et ça se
verra en soutenance à la première question.
