---
id: grilles
title: Évaluation — pondération et grilles
sidebar_position: 2
---

# Évaluation — pondération et grilles

Note **collective**, un îlot une note. Pas de bonus.

## Pondération

Chaque chantier est noté sur 20 par sa grille, puis pondéré.

| | Sur 20 |
|---|---|
| Chantier 0 — Prise en main de l'îlot | 2 |
| Chantier 1 — Mettre un device en service | 2 |
| Chantier 2 — Provisionner un device | 2,5 |
| Chantier 3 — Superviser une flotte | 2,5 |
| Chantier 4 — Mettre à jour une flotte | 2,5 |
| Chantier 5 — Gestion d'incident | 2,5 |
| **Contrôle continu** | **14** |
| Soutenance — post-mortem | 6 |
| **Total** | **20** |

Les chantiers 0 et 1 pèsent moins : ils sont plus courts, et surtout plus
guidés. L'écart entre îlots s'y fait peu.

## Principes communs aux grilles

Trois critères traversent tout le cours, et il vaut mieux les énoncer en début
de séance plutôt que de les découvrir au moment de la note.

**L'utilité opérationnelle.** Un schéma, un tableau, une note se jugent sur ce
qu'un tiers pourrait en faire. L'exhaustivité ne rapporte rien, la mise en
forme non plus.

**La preuve plutôt que l'affirmation.** Toute constatation doit s'appuyer sur
un extrait de journal, une capture horodatée, une sortie de commande. Un îlot
qui affirme sans montrer perd les points, même s'il a raison.

**Le raisonnement plutôt que le résultat.** Les notes de dix lignes pèsent
lourd, souvent plus que la manipulation. C'est délibéré : les manipulations
seront obsolètes dans trois ans, pas le raisonnement.

---

## Chantier 0 — Prise en main de l'îlot

| Critère | Points |
|---|---|
| Schéma : interfaces et adresses correctes | 4 |
| Schéma : services et ports | 3 |
| Schéma : sens de circulation et transformation du bridge | 3 |
| Vérificateur au vert, horodaté | 4 |
| Réponse sur le double message | 3 |
| Lisibilité opérationnelle de l'ensemble | 3 |

Le schéma est noté sur son utilité opérationnelle : un collègue n'ayant jamais
vu l'îlot doit pouvoir intervenir avec. Ni l'esthétique ni l'exhaustivité ne
sont valorisées.

Les exercices **« Pour aller plus loin »** sont facultatifs et sans points.
Ils occupent utilement les îlots en avance ; ils ne créent pas d'écart de
note.

## Chantier 1 — Mettre un device en service

| Critère | Points |
|---|---|
| Lecture du démarrage : partition, version, état de l'image | 5 |
| Quatre devices visibles, identifiants distincts | 5 |
| Tableau des codes de raison, avec la cause associée à chacun | 5 |
| Last Will démontré, capture horodatée | 5 |

Sur le tableau des codes de raison, c'est l'association au diagnostic qui est
notée, pas la liste. `15` sans « clé WPA fausse » ne vaut rien.

Attendez-vous à ce que peu d'îlots aient rencontré quatre codes différents.
Notez sur ce qu'ils ont réellement observé et su expliquer, pas sur le nombre.

## Chantier 2 — Provisionner un device

| Critère | Points |
|---|---|
| Le secret extrait du binaire v1, et le binaire v2 muet | 3 |
| Les trois refus d'enrôlement, avec leur message exact | 4 |
| Un device enrôlé, télémétrie à l'appui | 4 |
| Preuve de l'isolation ACL, extrait de journal du broker | 4 |
| Mesure du délai de révocation, **établie par le journal** | 5 |

Le dernier critère est le plus lourd, et c'est voulu. Un îlot qui annonce un
délai sans avoir lu le journal du broker a deviné — y compris s'il tombe
juste. La note porte sur l'établissement du fait, pas sur le chiffre.

Même exigence au quatrième critère : l'extrait `Denied PUBLISH` est la preuve.
Sans lui, l'îlot n'a constaté qu'une absence.

## Chantier 3 — Superviser une flotte

| Critère | Points |
|---|---|
| Les quatre étages de la chaîne, avec la colonne « si ça ne répond rien » | 3 |
| La preuve que le topic d'état ment, dans les **deux** cas | 5 |
| Deux panneaux ajoutés, chacun justifié par une décision | 3 |
| Une alerte qui sonne **en nommant le device**, journal nginx à l'appui | 4 |
| Les trois délais mesurés | 3 |
| Ce que la supervision ne voit pas | 2 |

Le deuxième critère est le plus lourd. Un îlot qui montre seulement le
`offline` tardif de la coupure d'alimentation n'a vu que la moitié du
problème — et c'est la moitié rassurante. Ce qui est noté, c'est d'avoir
établi que la révocation ne produit **rien**, et de l'avoir établi en
regardant la série, pas en nous croyant sur parole.

Au quatrième critère, l'étiquette `device` sur l'instance d'alerte n'est pas
un détail de présentation : sans elle, la notification est inexploitable à
quinze objets. Une alerte qui sonne sans nommer son sujet vaut la moitié des
points.

Sur les délais, même exigence qu'au chantier 2 : une valeur annoncée sans
horodatage à l'appui a été devinée, y compris si elle est juste. Et attendez
le relevé de l'ancrage du `group_interval` — l'îlot qui a compris qu'il se
compte depuis l'envoi précédent et non depuis le retour à la normale a
vraiment regardé ses propres chiffres.

Le dernier critère n'a pas de bonne réponse, seulement des réponses
défendables. Notez l'honnêteté du constat, pas l'ambition du remède. Un îlot
qui écrit « nous ne saurions pas qu'un device est mort s'il l'est depuis
assez longtemps pour sortir de la fenêtre » a mieux travaillé qu'un îlot qui
propose une architecture.

## Chantier 4 — Mettre à jour une flotte

| Critère | Points |
|---|---|
| Journal d'une mise à jour nominale, annoté | 4 |
| Trois interruptions documentées, avec leur signature distincte | 5 |
| Retour arrière démontré, captures avant et après | 5 |
| Note sur le critère de validation | 6 |

Sur les interruptions, ce qui est noté est la **distinction des signatures** :
un serveur injoignable et une connexion coupée en cours de transfert ne
produisent pas la même erreur, et confondre les deux envoie chercher la panne
au mauvais endroit.

La note sur le critère de validation est le livrable le plus lourd du
chantier. On attend qu'ils aient compris pourquoi un instantané produit des
faux négatifs, et qu'ils proposent un critère — temporel ou fonctionnel — en
le justifiant.

## Chantier 5 — Gestion d'incident

La note porte sur la conduite, pas sur la réussite. Un îlot qui n'a pas
trouvé la cause peut atteindre une bonne note ; un îlot qui l'a trouvée en
redémarrant tout au hasard, non.

| Critère | Points |
|---|---|
| Chronologie horodatée, avec la colonne des sources | 6 |
| Section détection, honnête et reliée aux choix du chantier 3 | 6 |
| Analyse : symptôme, cause immédiate, cause racine séparés | 4 |
| Ce qui a été écarté, et sur quelle preuve | 4 |
| Actions de prévention concrètes et vérifiables | 3 |
| Preuve du rétablissement, autre que « ça remarche » | 2 |

Les deux premiers critères font la moitié de la note, et c'est le point de
ce chantier.

**Sur la chronologie**, la colonne *Source* est le critère réel. Une ligne
horodatée sans source est un souvenir. Vérifiez en particulier l'heure de
début : elle se lit sur le dernier point du device dans InfluxDB, pas à
l'instant où l'îlot s'en est aperçu. Confondre les deux est l'erreur la plus
fréquente, et elle fausse tout le reste du document.

**Sur la détection**, notez l'honnêteté avant la performance. Un îlot qui
écrit « nous ne l'aurions pas su, parce que notre seuil était à dix minutes
et que nous n'avions pas ajouté de panneau par device » mérite les six
points. Un îlot que vous êtes allé chercher à T+40 et dont le post-mortem
laisse entendre qu'il a été prévenu par son alerte n'en mérite aucun.
Relevez vos propres heures pendant la séance : vous serez le seul à pouvoir
trancher.

**Sur l'analyse**, la cause immédiate est à la portée de tous une fois la
panne trouvée. Ce qui se note, c'est la cause racine — et elle est double :
une modification appliquée sans vérification, et l'absence de garde-fou qui
aurait signalé qu'un device authentifié ne publiait plus. Un îlot qui ne
voit que la première moitié obtient deux points sur quatre.

**Sur la prévention**, écartez sans discuter « être plus vigilants » et
« mieux documenter ». Une action se vérifie ou n'existe pas.

Le critère du rétablissement vaut peu volontairement : c'est le plus facile,
et le chantier ne porte pas là-dessus.

---

## Soutenance — post-mortem d'incident

Vingt minutes par îlot, questions comprises. Cinq îlots sur deux heures :
tenez l'horaire, ou les derniers passeront dans de mauvaises conditions.

| Critère | Points |
|---|---|
| Le symptôme : factuel, avec périmètre et horodatage | 4 |
| La démarche de diagnostic, reconstituable | 6 |
| La résolution, et la vérification qu'elle tient | 4 |
| Ce qu'ils changeraient : système, instrumentation, procédure | 4 |
| Réponses aux questions | 2 |

**La démarche porte le plus de points.** On veut pouvoir refaire le chemin :
ce qui a été soupçonné, ce qui a été écarté, et sur quelle preuve. Un îlot qui
raconte « on a regardé, c'était l'ACL » sans dire ce qu'il a éliminé avant
n'expose pas un diagnostic, il expose une conclusion.

**Un post-mortem qui conclut « ça remarchait après un redémarrage » sans savoir
pourquoi n'en est pas un.** Ne soyez pas tenté d'être indulgent : c'est le cœur
de l'exercice, et un redémarrage qui répare une panne qu'on n'a pas comprise
est le pire des faux positifs en exploitation.

**Sans mise en cause.** Un îlot qui désigne un coupable — dans l'équipe ou
ailleurs — perd les points du dernier critère. On y parle de ce qui a rendu
l'erreur possible, jamais de qui l'a faite. Annoncez-le avant les soutenances,
pas après.

### Questions à garder en réserve

À poser quand une soutenance est trop lisse, ou pour départager.

- Qu'est-ce qui vous aurait fait voir cet incident plus tôt ?
- Combien de temps auriez-vous mis sans l'avoir déjà vu en séance ?
- Si cette panne touchait 500 devices au lieu d'un, qu'est-ce qui changerait
  dans votre démarche ?
- Qu'est-ce qui, dans votre instrumentation actuelle, ne vous aurait rien dit ?
