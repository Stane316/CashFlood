# S8c — fermeture de M8U-5, la mesure seule

**Lot** : S8c (`fix/m8u-5-01-densite-du-tableau`), 07/12/2026. Ce lot ne touche **aucune ligne de
code produit** : il constate et il ferme.

## 1. Ce que disait la fiche

> « S8c — densite du tableau : verifier d'abord que la barre du bas suffit, sinon fusionner deux
> colonnes en une (320 / 500). »

La condition etait donc : **mesurer avant de redessiner**.

## 2. Ce que la mesure dit

Banc `src/outils/banc_design/captures_ecrans.cpp`, jeu de donnees identique, plateforme `offscreen`,
quatre tailles de fenetre. La colonne « defilement » est `horizontalScrollBar()->maximum()`, c'est a
dire le nombre de pixels qu'il faut faire defiler pour voir la fin du tableau.

| Fenetre | Budgets : viewport / entetes / defilement | Operations | Categories |
|---|---|---|---|
| 896 x 600 | 880 / 880 / **0** | 880 / 880 / **0** | 880 / 880 / **0** |
| 960 x 600 | 894 / 894 / **0** | 880 / 880 / **0** | 880 / 880 / **0** |
| 1100 x 720 | 1 034 / 1 034 / **0** | 1 020 / 1 020 / **0** | 1 020 / 1 020 / **0** |
| 1280 x 800 | 1 214 / 1 214 / **0** | 1 200 / 1 200 / **0** | 1 214 / 1 214 / **0** |

**Le defilement horizontal est a 0 partout.** Les entetes occupent exactement le viewport : il n'y a
plus ni debordement a droite, ni trou gris.

## 3. Pourquoi la fusion de colonnes n'a pas eu lieu

M8U-5 est ne d'un **manque de largeur**, pas d'un defaut du tableau : a 1100 px de fenetre et avec la
barre laterale de 232 px, le viewport faisait 802 px pour 807 px d'entetes. Les colonnes n'etaient pas
trop larges ; la fenetre etait trop etroite pour elles.

1. **S8a** supprime les 232 px de la barre laterale : la pile de pages passe de 804 a 1 036 px, et le
   defilement tombe a 0 des la premiere mesure.
2. **S8b** termine le travail : les deux colonnes de texte du tableau des budgets prennent l'espace
   libre, la colonne de progression passe de 200 a 260 px. Le tableau remplit sa largeur au lieu de
   laisser 227 px de vide a droite.

Fusionner deux colonnes aurait **coute** de l'information (un tableau de six colonnes devenu
illisible) pour resoudre un probleme deja resolu par la largeur. La decision de ne pas le faire est
inscrite ici pour qu'on ne la repose pas dans six mois.

## 4. Ce qui reste vrai, et qui n'est pas M8U-5

- **Le tableau defile verticalement.** A 720 px, 25 operations ne tiennent pas : quatre lignes sont
  visibles et l'on fait defiler. C'est le comportement normal d'un tableau, et ce n'est pas le
  defaut qui parlait de largeur.
- **La hauteur du tableau des operations est passee de 71 a 217 px** entre S8a-v2 et S8b a
  1100 x 720 (une ligne -> quatre lignes). La cause etait l'en-tete de page duplique et la barre de
  filtres a cinq lignes ; c'est S8b qui les a repris.

## 5. Les preuves

| Controle | Resultat |
|---|---|
| `tests` (coeur, 423 cas) | **423 PASS / 0 FAIL** |
| `tests_ui` (12 cas d'interface) | **12 PASS / 0 FAIL** |
| Pilote de recette (R-01 a R-25) | **24 PASS / 1 FAIL** — R-09, instrument |
| Compilation de l'application | **0 erreur / 0 avertissement** |
| Captures des quatre tailles | `docs/design/captures/tailles/` |

Le registre des defauts est mis a jour : `M8U-5` passe a **ferme**, avec la mesure ci-dessus.
