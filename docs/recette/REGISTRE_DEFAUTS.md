# Registre des defauts — recette M8

> **Mise à jour du 07/12/2026 (lot M6-fix-01)** : `DEF-FILTRES-01` est **CORRIGÉ** et **vérifié**.
> Les trois lignes de recette qui l'avaient révélé — R-10, R-11 et R-17 — sont repassées de FAIL à
> PASS avec le même instrument (`src/outils/pilote_recette/pilote.cpp`), la sortie avant/après étant archivée dans
> `sorties_pilote/sortie_avant_correctif.txt` et `sorties_pilote/sortie_apres_correctif.txt`. Le statut du défaut,
> plus bas, passe donc à **fermé**. Ce qui a été fait : voir § « Correction ».


**Un defaut, une entree.** Une entree nait d'un FAIL de la recette (`docs/recette/RECETTE_M8_R01_R26.md`),
et elle ne disparait que par une correction verifiee. Un FAIL ne se corrige pas pendant la recette
(fiche M8 § 4.3) : il entre ici, avec sa gravite, et il attend son lot.

| | |
|---|---|
| **Ouvert le** | 07 / 12 / 2026, au passage technique de la recette |
| **Version** | `develop` = `93603a9` (fusion de la PR #36) |
| **Defauts ouverts** | **0** (au 07/12/2026, apres fermeture de `M8U-5`) |
| **Defauts fermes** | **2** (`DEF-FILTRES-01`, `M8U-5`) |

---

## DEF-FILTRES-01 — la barre de filtres ne se rafraichit jamais

| | |
|---|---|
| **Gravite** | **Haute** — la page Transactions est l'ecran de consultation principal du produit, et ses filtres sont la fonction du module M4 |
| **Trouve par** | recette M8, lignes **R-10**, **R-11** et **R-17** (un seul defaut, trois symptomes) |
| **Ou** | `src/ui/widgets/barre_filtres.cpp:47` (construction) ; aucune methode publique pour remplir a nouveau |
| **Etat** | **ouvert**, non corrige (regle du 4.3) |
| **Lot propose** | S8 « rafraichissement de la barre de filtres » — 1 h 30, P1 |

### Ce qu'on voit

1. **R-10** — renommer un compte : le nouveau nom apparait dans le tableau des transactions, mais le
   filtre des comptes affiche toujours l'ancien (`[Tous les comptes ; Courant]` alors que le compte
   s'appelle « Courant renomme »).
2. **R-11** — renommer une categorie : le filtre des categories garde les 9 noms d'origine.
3. **R-17** — apres une reinitialisation, le filtre reste sur « Alimentation » (index 1) au lieu de
   revenir a « Toutes les categories ».
4. **Non vu par la recette, mais meme cause** : un compte ou une categorie **cree** apres le demarrage
   n'apparait pas non plus dans les filtres. Mesure pendant la preparation de R-16 : deux comptes en
   base, `filtre des comptes = [Tous les comptes ; Courant]`.

### Ce que dit le code

```cpp
// barre_filtres.cpp, constructeur (ligne 47)
remplir_listes();     // <-- le SEUL appel de tout le depot
```

`grep -rn "remplir_listes" src/` ne rend que la definition (`barre_filtres.cpp:92`), l'appel du
constructeur (ligne 47) et `DialogueTransaction::remplir_listes()`, qui est une autre methode. Il
n'existe donc **aucun** chemin par lequel la liste des comptes ou des categories d'un filtre peut etre
reconstruite apres la construction de la page.

### Pourquoi les tests ne l'ont pas vu

Les 423 tests verifient le **modele** et les **services** : ils ne construisent pas la barre de filtres
(elle est dans `src/ui/`, que les tests n'incluent pas). C'est exactement la frontiere entre les tests
et la recette : le calcul est juste, mais l'ecran ne se met pas a jour.

### Consequence pour l'utilisateur

- une categorie creee n'est pas filtrable tant que l'application n'est pas relancee ;
- une categorie supprimee reste proposee, et la choisir donne une liste vide sans explication ;
- un renommage n'est pas visible dans les filtres, alors qu'il l'est partout ailleurs.

### Correctif propose (non applique)

1. Rendre `remplir_listes()` publique (`rafraichir_listes()`), en vidant les trois listes avant de les
   remplir, et en re-selectionnant l'entree neutre (`currentData() == 0`) ;
2. l'appeler depuis `PageTransactions::rafraichir()`, donc sur `comptes_modifies`,
   `categories_modifiees` et `donnees_reinitialisees` — les trois signaux existent deja (RT-17) ;
3. un test d'interface dans `tests/` : renommer un compte puis verifier le texte de l'entree.

**Pourquoi on ne le fait pas maintenant** : une recette qui corrige n'est plus une recette. Le
correctif a sa place dans un lot, avec sa propre recette (R-10, R-11, R-17 rejoues) et sa revue.

## Correction — lot M6-fix-01 (07/12/2026)

**Deux causes, pas une.** Le diagnostic du défaut n'en nommait qu'une ; la seconde est apparue en
rejouant la recette.

1. **La barre ne relisait jamais ses listes.** `BarreFiltres::remplir_listes()` n'était appelée que
   dans le constructeur. Correction : nouvelle méthode publique `rafraichir_listes()`, idempotente
   (elle vide avant de remplir), qui **conserve la sélection par identifiant** et retombe sur
   l'entrée neutre si la ligne a disparu. `PageTransactions::rafraichir()` l'appelle à chaque
   rechargement, puis relit les deux critères concernés (`compte_id`, `categorie_id`) pour que le
   tableau ne reste pas filtré sur une ligne supprimée.
2. **La page des transactions n'écoutait pas la réinitialisation.** `PageBudgets` et `PageReglages`
   étaient connectées à `ServiceDonnees::donnees_reinitialisees` ; les pages Comptes, Transactions et
   Catégories ne l'étaient pas — elles gardaient donc à l'écran des lignes effacées, et la barre de
   filtres avec elles (R-17). Correction : les trois connexions sont faites dans
   `FenetrePrincipale`, là où tout le câblage entre services et pages est déjà écrit.

**Preuves.**

| Contrôle | Avant | Après |
|---|---|---|
| `tests_ui` (nouveau projet, 12 cas d'interface sur la barre) | n'existait pas | **12 PASS / 0 FAIL** |
| `tests` (423 cas, sans interface) | 423 PASS / 0 FAIL | **423 PASS / 0 FAIL** |
| Compilation application | 0 erreur, 0 avertissement | **0 erreur, 0 avertissement** |
| Recette R-10 | FAIL | **PASS** |
| Recette R-11 | FAIL | **PASS** |
| Recette R-17 | FAIL | **PASS** |

**Ce que le correctif ne prétend pas.** La recette a été rejouée avec le même instrument (le pilote,
en mode `offscreen`) : R-09 échoue avant **et** après, pour une raison d'instrument (le sélecteur de
fichiers natif ne se referme pas sans écran), et R-26 n'a pas été au bout (délai global du pilote).
Ces deux lignes ne disent rien du produit ni du correctif ; elles sont à rejouer au passage officiel
sous Windows.

---

# Mise a jour du 07/12/2026 (lot S8c) : `M8U-5` est FERME

`M8U-5` est le dernier defaut ouvert du chantier M8-U. Il est ferme **par la mesure**, pas par une
retouche du tableau : les trois lots de design (S8a, S8a-v3, S8b) ont fait passer assez de largeur
au contenu pour que le tableau ne defile plus **horizontalement** a aucune des tailles de fenetre du
produit.

## M8U-5 — le tableau des budgets debordait horizontalement

| | |
|---|---|
| **Gravite** | **Moyenne** — la sixieme colonne du tableau des budgets sortait de l'ecran : il fallait faire defiler pour lire le pourcentage de progression |
| **Trouve par** | recette M8, mesure du banc de capture (`src/outils/banc_design/captures_ecrans.cpp`) |
| **Symptome mesure** | a 1100 px de fenetre, avec la barre laterale de 232 px : viewport **802 px**, entetes **807 px**, soit **5 px de defilement horizontal** obligatoire |
| **Etat** | **ferme** le 07/12/2026 |

### Ce qui l'a ferme

Le defaut n'etait pas un defaut du tableau : c'etait un **manque de largeur**. Trois lots s'y sont
attaques, dans cet ordre :

1. **S8a** (barre de navigation en bas) rend 232 px a la zone de contenu : la pile de pages passe de
   804 a **1 036 px**. Le defilement horizontal tombe deja a **0** a 1100 px. C'est le constat qui a
   transforme S8c : plus besoin de fusionner deux colonnes en une.
2. **S8a-v3** agrandit le dock sans reprendre de largeur aux pages (il ne prend que de la hauteur).
3. **S8b** termine le travail en largeur : les deux colonnes de texte du tableau des budgets prennent
   l'espace libre (`Stretch`), la progression passe de 200 a **260 px**. Le tableau occupe enfin toute
   la largeur disponible : `entetes = viewport`, **0 px** de defilement, et plus de trou gris a droite.

### La mesure de fermeture

Banc `captures_ecrans`, quatre tailles de fenetre, meme jeu de donnees, plateforme `offscreen` :

| Fenetre | Tableau des budgets (viewport / entetes / defilement) | Tableau des operations | Tableau des categories |
|---|---|---|---|
| 896 x 600 | 880 / 880 / **0** | 880 / 880 / **0** | 880 / 880 / **0** |
| 960 x 600 | 894 / 894 / **0** | 880 / 880 / **0** | 880 / 880 / **0** |
| 1100 x 720 | 1 034 / 1 034 / **0** | 1 020 / 1 020 / **0** | 1 020 / 1 020 / **0** |
| 1280 x 800 | 1 214 / 1 214 / **0** | 1 200 / 1 200 / **0** | 1 214 / 1 214 / **0** |

**Ce que la fermeture ne pretend pas.** Un tableau de 25 operations defile **verticalement** a
720 px : c'est normal, c'est ce que fait un tableau, et ce n'est pas M8U-5 (qui parlait de la
largeur). La hauteur, elle, a augmente de **+146 px** pour le tableau des operations entre S8a-v2 et
S8b (71 -> 217 px a 1100 x 720), ce qui donne quatre lignes visibles au lieu d'une.

**Preuves.** `tests` **423 PASS / 0 FAIL**, `tests_ui` **12 PASS / 0 FAIL**, pilote **24 PASS / 1 FAIL**
(R-09, instrument), compilation **0 erreur / 0 avertissement**, captures des quatre tailles dans
`docs/design/captures/apres/`.

**Reste ouvert a la date du 07/12/2026 : aucun defaut du chantier M8-U.** Le seul FAIL de recette
encore constate est **R-09**, et il est qualifie : defaut d'instrument (le selecteur de fichiers natif
ne se referme pas en mode `offscreen`), a rejouer au passage officiel sous Windows.

