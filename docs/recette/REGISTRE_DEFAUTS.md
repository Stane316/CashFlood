# Registre des defauts — recette M8

**Un defaut, une entree.** Une entree nait d'un FAIL de la recette (`docs/recette/RECETTE_M8_R01_R26.md`),
et elle ne disparait que par une correction verifiee. Un FAIL ne se corrige pas pendant la recette
(fiche M8 § 4.3) : il entre ici, avec sa gravite, et il attend son lot.

| | |
|---|---|
| **Ouvert le** | 07 / 12 / 2026, au passage technique de la recette |
| **Version** | `develop` = `93603a9` (fusion de la PR #36) |
| **Defauts ouverts** | **1** |
| **Defauts fermes** | 0 |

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
