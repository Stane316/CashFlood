# Dossier 05 — la recette M8 : ce que les tests ne prouvent pas

**Projet** : Ca$hfl00d — gestion de finances personnelles · Groupe 16, IFRI/UAC
**Version recettée** : 0.7 (MVP), `develop` = `93603a9` (fusion de la PR #36)
**Passage** : 07/12/2026 · **Résultat** : **23 PASS / 3 FAIL sur 26 lignes**, 9 captures
**Preuves** : `docs/recette/RECETTE_M8_R01_R26.md` (la grille signée), `docs/recette/captures/`
(9 captures + 13 annexes), `docs/recette/REGISTRE_DEFAUTS.md` (le défaut trouvé),
`src/outils/pilote_recette/` (l'instrument et sa sortie brute)

---

## 1. La question à laquelle ce dossier répond

Le projet porte une exigence, **EX-Q5** : « l'interface est utilisable ». Ce n'est pas une exigence
de code, c'est une exigence de **produit** — et elle ne se démontre pas en lisant un `.cpp`.

Ce dossier répond à une question précise, et à une seule :

> **Un utilisateur qui n'a jamais vu le code peut-il saisir un compte, une opération et un budget,
> sauvegarder sa base, la réinitialiser, quitter et retrouver ses données au redémarrage ?**

La réponse est **oui, sauf pour les filtres** (§ 5). C'est une réponse mesurée, datée, et reproductible :
elle vient d'un passage complet sur une base neuve, pas d'une impression.

## 2. Deux instruments, deux vérités différentes

| | Les **423 tests** | La **recette R-01 à R-26** |
|---|---|---|
| Ce qu'ils regardent | le calcul : un solde, une période, une réinitialisation | l'écran : ce qui s'affiche, ce qu'on peut cliquer, ce qui reste après un redémarrage |
| Comment | `tests/tests.pro`, sans interface | Qt Creator, base neuve, souris et clavier |
| Ce qu'ils prouvent | que **le résultat est juste** | que **le logiciel sert à quelque chose** |
| Ce qu'ils ne voient jamais | qu'un filtre n'a pas été rafraîchi (il n'y a pas de filtre dans les tests) | qu'un calcul est faux sur un cas limite (la recette n'en a pas le temps) |

**Le défaut trouvé est l'illustration exacte de cette frontière** : la base était juste, le tableau
des transactions juste, les soldes justes — et pourtant une catégorie créée n'était pas filtrable.
Aucun des 423 tests ne pouvait le voir, parce que la barre de filtres n'existe pas dans leur monde.

## 3. La méthode

1. **Base neuve.** Le fichier `cashflood.db` est supprimé avant de commencer : sinon on récette un
   état qu'on ne saurait pas décrire.
2. **L'ordre de la fiche.** Les cinq blocs se suivent (lancement, sauvegarde, propagation,
   réinitialisation, cas limites) ; deux lignes ont une **préparation** explicite (R-17 se prépare
   avant R-16 ; R-24 se remet en état après).
3. **Une ligne = PASS ou FAIL**, jamais « à peu près », et la valeur observée est écrite à côté.
4. **On ne corrige pas pendant la recette** (fiche M8 § 4.3). Un FAIL devient une entrée de registre
   avec sa gravité. Corriger à chaud, c'est récetter un code que personne n'a relu.
5. **L'instrument est archivé.** Le passage a été fait par le pilote `src/outils/pilote_recette/pilote.cpp`
   (voir § 8) : il assemble l'application exactement comme `src/main.cpp`, agit sur les **vrais**
   widgets par leur `objectName`, lit ce qui est affiché, et enregistre les captures par
   `QWidget::grab()`. Sa sortie brute est jointe : chaque verdict du document se retrouve, ligne pour
   ligne, dans `sortie_pilote.txt`.

## 4. Les résultats

| Bloc | Lignes | PASS | FAIL |
|---|---|---|---|
| 1 — Lancement et navigation | R-01 à R-08 | 8 | 0 |
| 2 — Sauvegarde | R-09 | 1 | 0 |
| 3 — Propagation | R-10 à R-14 | 3 | **2** |
| 4 — Réinitialisation | R-15 à R-21 | 6 | **1** |
| 5 — Menus, fermeture, cas limites | R-22 à R-26 | 5 | 0 |
| **Total** | **26** | **23** | **3** |

**Les trois FAIL sont un seul défaut** — `DEF-FILTRES-01` — et non trois problèmes indépendants :

- **R-10** : après un renommage de compte, le tableau affiche le nouveau nom, le filtre des comptes
  garde l'ancien ;
- **R-11** : après un renommage de catégorie, le filtre des catégories garde les 9 noms d'origine ;
- **R-17** : après une réinitialisation, le filtre reste sur une catégorie au lieu de revenir à
  « Toutes les catégories ».

## 5. Le défaut trouvé : `DEF-FILTRES-01`

**Ce qu'on voit.** La barre de filtres de la page Transactions affiche les comptes et les catégories
tels qu'ils existaient **au démarrage**. Toute création, tout renommage et toute suppression
postérieurs ne s'y voient qu'après avoir relancé l'application.

**Ce que dit le code.** `BarreFiltres::remplir_listes()` n'est appelée qu'**une fois**, dans le
constructeur (`barre_filtres.cpp:47`). Le dépôt ne contient aucun autre appel : il n'existe donc aucune
voie pour reconstruire ces listes.

**Gravité : haute.** Les filtres sont la fonction du module M4, et la page Transactions est l'écran de
consultation principal. Concrètement : sur une base neuve, on crée un compte, on veut filtrer par ce
compte — et il n'est pas dans la liste.

**Ce qui a été fait, et ce qui ne l'a pas été.** Le défaut est **entré au registre** avec sa gravité,
son symptôme, la ligne de code et un correctif proposé en trois points (`REGISTRE_DEFAUTS.md`). Il
**n'est pas corrigé** : c'est la règle. Le correctif proposé fait une vingtaine de lignes (rendre
`remplir_listes()` publique, vider avant de remplir, rappeler depuis `PageTransactions::rafraichir()`,
et un test d'interface). Il demande son propre lot et sa propre recette : **R-10, R-11 et R-17 rejoués**.

## 6. Les huit écarts entre la fiche M8 et le produit

La fiche M8 a été écrite **avant** la page Réglages (M5-U-2) et avant que le bandeau « Aucun compte »
devienne un **état vide** (lot L9). Huit lignes décrivent donc l'application d'avant ; les juger à la
lettre aurait donné huit FAIL qui n'en sont pas. Le tableau complet, avec le fichier et la ligne du
code, est en tête de la grille. Les deux plus importants :

- **R-04 à R-07** : il n'y a plus de bandeau jaune. L'état vide dit la même chose, là où ça compte
  (sur la page qui n'a rien à montrer), et le refus de saisir une opération sans compte est une boîte
  explicite. **Le comportement attendu est conservé, la forme a changé.**
- **R-24** : la fiche attendait une boîte d'erreur **et aucune fenêtre**. Aujourd'hui la fenêtre
  s'ouvre et affiche « La base de données n'a pas pu être ouverte », le chemin essayé et la cause. La
  fiche s'est trompée dans le bon sens : on note PASS, et on écrit pourquoi.

**Aucun de ces écarts n'a été « corrigé ».** Ni la fiche (ce serait un lot de documentation), ni le
code (ce serait une régression déguisée) : ils sont consignés.

## 7. Ce que les captures prouvent

| Capture | Ligne | Ce qu'on y lit |
|---|---|---|
| `01_lancement.png` | R-01, R-02, R-03 | le titre, les trois menus, les cinq entrées, **le chemin de la base dans la barre d'état**, 0 compte |
| `02_comptes_vide.png` | R-04, R-07 | l'état vide « Aucun compte pour l'instant » et son bouton |
| `03_transactions.png` | R-10 | la barre de filtres remplie, le tableau, et le nouveau nom de compte **dans le tableau** |
| `04_budgets.png` | R-14 | un budget avec sa progression, et la période **démarrée le 15** |
| `05_categories.png` | R-11 | les 9 catégories, 8 personnalisées, 1 système |
| `06_reglages.png` | R-14, R-21 | « Le mois commence le 15 », « Règle enregistré : le 15 du mois », l'aperçu de période |
| `07_reinitialisation.png` | R-16 | le dialogue complet : le résumé de ce qui va être effacé, la case de sauvegarde, la destination, le mot **EFFACER** |
| `08_a_propos.png` | R-22 | « Groupe 16 — IFRI/UAC — version 0.7 (MVP) » et la **version de Qt** |
| `09_menu_fichier.png` | R-02 | le menu Fichier : Sauvegarder (Ctrl+S), Réinitialiser, Quitter (Ctrl+Q) |

Les treize `annexe_*.png` documentent les cas limites : la boîte « Aucun compte », la suppression d'un
compte qui contient des opérations, l'échec de sauvegarde (« Rien n'a été effacé »), la page d'une base
inutilisable, et la fenêtre réduite.

## 8. Les limites de ce passage — à lire avant de conclure

**Ce passage est un passage technique, pas le passage officiel.** Il a été fait :

- sur **Linux (Debian 13) + Xvfb**, avec **Qt 5.15.15** — alors que le rendu est jugé sur
  **Windows + Qt 5.12.12**. Les comportements observés ne dépendent pas du système (aucun chemin
  n'est codé en dur, tout passe par `QStandardPaths`), mais **le rendu visuel, lui, diffère** : les
  captures ne montrent pas la police, les marges ni la barre de titre de Windows ;
- avec **un pilote** au lieu d'une main : le pilote clique les mêmes boutons et lit les mêmes textes,
  mais il ne « voit » pas ce qui est laid. Un humain l'aurait vu ;
- **sauf le sélecteur de fichiers** du dialogue de réinitialisation : il ne se signale pas comme
  dialogue modal au pilote, qui a donc fixé la destination par la méthode publique
  `definir_destination()` — celle-là même qu'appelle le bouton « Parcourir… ». Les deux sauvegardes
  (R-09, R-16) ont bien écrit leur fichier sur le disque.

**Ce qui reste à faire** : rejouer les 26 lignes **à la main, sous Windows, Qt 5.12.12** (1 h 30), et
confirmer les 3 FAIL. Le document a deux lignes de signature pour cette raison : la première est
remplie, la seconde ne l'est pas.

## 9. Ce que la recette a apporté

1. **Un défaut réel, invisible pour les tests** — `DEF-FILTRES-01`, gravité haute. C'est la raison
   d'être d'une recette : elle a trouvé ce que 423 tests ne pouvaient pas trouver.
2. **Une confirmation sur les cas qui font peur.** R-16 (réinitialisation avec sauvegarde) et R-19
   (sauvegarde en échec) sont les deux lignes où l'on pouvait perdre des données. Les deux passent,
   et le message d'échec dit exactement ce qu'il faut : « Rien n'a été effacé ».
3. **Une phrase qu'on peut écrire dans le rapport sans mentir** (§ 10).

## 10. La phrase à recopier dans le rapport

> La recette M8 (R-01 à R-26) a été passée sur une base neuve le 07/12/2026, sur la version `93603a9`
> du dépôt. Les 26 lignes ont un verdict : **23 PASS, 3 FAIL**. Les trois FAIL relèvent d'un même
> défaut, `DEF-FILTRES-01` (la barre de filtres n'est jamais rafraîchie), inscrit au registre avec une
> gravité haute et un correctif proposé, et non corrigé pendant la recette. Les neuf captures sont
> archivées avec le document signé. Le passage présenté ici est un passage technique (Linux, Qt
> 5.15.15) ; le passage officiel sur Windows avec Qt 5.12.12 reste à faire et fera l'objet de la
> seconde signature.

---

**Où sont les preuves** : `RECETTE_M8_R01_R26.md` (grille et signature) · `captures/` (9 + 13) ·
`REGISTRE_DEFAUTS.md` (le défaut) · `src/outils/pilote_recette/pilote.cpp` et `sorties_pilote/sortie_pilote.txt` (l'instrument et
sa sortie) · `git log --oneline test/m8-recette-02-resultats-et-rapport`.
