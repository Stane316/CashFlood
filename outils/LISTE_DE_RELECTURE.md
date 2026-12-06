# Liste de relecture — 12 points (fiche M9, §4.2)

**À qui sert ce document.** Le script `controle_qualite.py` juge la forme ; il ne juge pas le
fond. Cette liste est la partie que personne ne peut automatiser : on la coche à la main, sur son
propre code d'abord, puis un **autre** membre relit (Fulbert relit Stane, Stane relit Fulbert…).
**Une case non cochée n'est pas un oubli : c'est soit une correction à faire, soit une phrase à
écrire ici pour expliquer pourquoi on laisse.**

    Module relu : ______________________   Auteur : ______________
    Relecteur  : ______________________   Date   : ____ / ____ / ________

## Les douze points

| # | Question | Comment vérifier | Fait |
|---|---|---|---|
| 1 | Le nom dit-il ce que la chose fait, sans lire le corps ? | lire seulement les signatures | ☐ |
| 2 | La classe a-t-elle **une** responsabilité, que son commentaire énonce — et la limite (« ne fait pas… ») ? | lire le commentaire de classe sans le code | ☐ |
| 3 | Chaque commentaire explique-t-il le **pourquoi** et non le **quoi** ? | cacher le code : le commentaire a-t-il encore un sens ? | ☐ |
| 4 | Y a-t-il du SQL ou de la règle métier dans une page ? | chercher `QSql`, des `if` métier dans `src/ui/` | ☐ |
| 5 | Les services valident-ils (nom vide, montant ≤ 0, doublon) **avant** d'écrire ? | lire la première moitié de chaque fonction publique | ☐ |
| 6 | Chaque `new` d'objet Qt a-t-il un parent (ou un `delete` clair) ? | chercher chaque `new` | ☐ |
| 7 | Y a-t-il une variable globale ou un singleton caché ? | chercher `static` hors constantes | ☐ |
| 8 | Chaque slot branché sur un widget est-il nommé `sur_objet_événement` ? | lister les `connect` | ☐ |
| 9 | Les messages d'erreur parlent-ils à l'utilisateur (français, actionnable) ? | provoquer l'erreur et lire | ☐ |
| 10 | Quelqu'un d'autre peut-il expliquer ce code après l'avoir lu ? | lui demander, sans intervenir | ☐ |
| 11 | La compilation est-elle propre, sans avertissement (fiche §4.1) ? | Construire ▸ Reconstruire tout, panneau **Problèmes** vide — application **et** `tests/tests.pro` | ☐ |
| 12 | L'auteur a-t-il fait ses **deux mutations** (fiche §3.5) et vu les tests rougir ? | `git status` propre, deux essais notés ici : | ☐ |

> Points 11 et 12 : ce sont les deux conditions que la fiche place **avant** la relecture (§4.1 et
> §3.5). Les inclure ici évite qu'un module arrive « relu » alors qu'il n'a jamais été compilé
> proprement ni éprouvé par mutation.

## Ce que le script ne voit pas — et qu'on regarde donc ici (5 points de plus, facultatifs)

Coche-les si le module est concerné ; laisse vide sinon.

- ☐ **Prédicats** : une fonction qui renvoie un booléen porte-t-elle un nom affirmatif (`est_vide()`,
  jamais `n_est_pas_vide()`) ?
- ☐ **Cohérence `.ui` ↔ code** : le même mot pour la même chose partout (un `objectName` renommé
  dans le `.ui` l'a-t-il été dans les `m_ui->…` ?).
- ☐ **Messages** : orthographe, accents, ton.
- ☐ **Fonctions longues justifiées** : un `AVERT LEN-01` restant a-t-il sa raison écrite dans le
  code (pas seulement à l'oral) ?
- ☐ **Doublons** : le même morceau de logique n'est-il pas copié-collé à deux endroits ?

## Dérogations en vigueur (décision **A6** du 05/12/2026)

**Les accents restent.** Le code, les commentaires et les messages sont écrits en français
accentué ; on ne translittère rien.

Ce que cela signifie exactement, vérifié dans le script livré :

1. **Aucune règle du script ne réclame de l'ASCII.** Les 51 règles documentées ont été passées en
   revue : il n'existe pas de règle « pas d'accent ». La règle `ENC-01` exige au contraire l'**UTF-8**,
   c'est-à-dire précisément ce qu'il faut pour que « Catégories » s'affiche.
2. Il n'y a donc **rien à désactiver** dans la configuration, et surtout **rien à contourner fichier
   par fichier** : la dérogation est portée par le fait qu'aucune règle ne la contredit.
3. Deux endroits seulement demandent de l'ASCII, et ils sont **hors du script** : `LISEZMOI.txt`
   (lu par des outils qui ne devinent pas l'encodage) et les `.pri`/`.pro` (qmake). Ils sont déjà
   sans accent et le restent.
4. Si une règle d'accents apparaissait un jour (version suivante de la fiche), elle serait
   **désactivée en configuration** — dans une entrée dédiée de ce document et dans l'appel
   `--ignorer`, jamais par des `qualite:ignore` semés dans le code.

## Comment on s'en sert

1. L'auteur lance le script sur son module :
   `python outils/controle_qualite.py --racine . | Select-String "page_comptes"`
   (le **nom de fichier**, pas le chemin) et corrige **dans cet ordre** : accolades
   (`FMT-06`), noms (`NOM-*`), constantes (`MAGIE-01`), commentaires (`COM-*`), fonctions longues
   (`LEN-01`) — c'est l'ordre de la fiche §4.4, étape 4.
2. L'auteur coche les points 1 à 10, 11 et 12, puis **commite** (un commit par type de correction :
   un commit « tout reformater » mélangé à un changement de sens est illisible).
3. Le relecteur reprend la liste **sans regarder les commits** et coche à son tour. Là où les deux
   listes diffèrent, il y a un désaccord à vider avant la fusion.
4. Toute case laissée vide porte une phrase, en bas de ce document ou dans la demande de fusion.
