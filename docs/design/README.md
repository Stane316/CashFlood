# Dossier `docs/design` — chantier M8-U (design I)

Ce dossier porte les **preuves de mesure** du remplacement de la barre latérale par une barre de
navigation en bas. Il ne contient aucun code du produit : seulement un banc de mesure, ses rapports
et ses captures.

| Chemin | Ce que c'est |
|---|---|
| `outils/captures_ecrans.cpp` | le banc de mesure : construit la vraie fenêtre, ouvre les 5 pages, mesure, capture |
| `outils/captures_ecrans.pro` | le projet qmake du banc — **séparé** de `Cashflood.pro`, il ne pèse pas sur le build du produit |
| `mesures/avant.txt` | la sortie du banc sur `develop` (barre latérale de 232 px) |
| `mesures/apres.txt` | la sortie du banc sur `feat/design-01-barre-de-navigation` |
| `mesures/pilote_sur_s8a.txt` | le passage complet du pilote (R-01 à R-26) sur la branche S8a |
| `captures/avant/` | les 5 écrans, 1100 × 720, avant |
| `captures/apres/` | les 5 écrans, 1100 × 720, après |
| `S8A_BARRE_DE_NAVIGATION.md` | la fiche du composant `BarreNavigation` (C11) |

## Pourquoi un banc, et pas une capture d'écran à la main

La fiche de S8a demande trois choses mesurables : **les 5 pages s'ouvrent depuis la barre**, la
largeur utile passe **de 880 à 1 100 px**, et le tableau des budgets ne demande **plus de
défilement horizontal**. Une capture d'écran ne prouve aucune des trois : elle ne dit ni quelle
page est affichée, ni combien de pixels fait le tableau.

Le banc répond aux trois, chiffres en main, et il **sort en code d'erreur 1** si une seule page ne
s'ouvre pas par la barre. C'est un test, sous une autre forme.

## Lancer le banc

```bash
mkdir -p build-captures && cd build-captures
qmake /chemin/vers/src/outils/banc_design/captures_ecrans.pro
make -j6

# sous Linux sans écran (le cas de la machine de mesure) :
QT_QPA_PLATFORM=offscreen ./captures_ecrans /tmp/captures

# sous Windows, dans Qt Creator : ouvrir captures_ecrans.pro, Ctrl+R, arguments = un dossier
```

Le banc crée une base neuve dans le dossier de sortie (`mesure.db`), y met 2 comptes, 5 catégories,
24 opérations et 2 budgets, puis écrit cinq captures et un rapport sur la sortie standard. Il ne
touche **jamais** la base de l'utilisateur : elle est créée dans le dossier qu'on lui passe.

## Comparer deux versions

Le même fichier compile contre `develop` **et** contre une branche : c'est ce qui rend les deux
séries comparables, ligne à ligne.

```bash
git worktree add /tmp/avant develop                      # la version d'avant
cp src/outils/banc_design/captures_ecrans.* /tmp/avant/src/outils/banc_design/   # le banc, copié
# puis compiler les deux dossiers séparément et comparer mesures/avant.txt et mesures/apres.txt
```

C'est exactement ce qui a été fait le 07/12/2026 : `mesures/avant.txt` vient d'un `git worktree`
de `develop`, pas d'un souvenir.
