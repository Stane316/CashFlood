# S8a — `BarreNavigation` (composant C11)

**Branche** : `feat/design-01-barre-de-navigation` · **Base** : `develop` = `13c33b5`
**Lot** : S8a — « le composant seul, inséré dans `fenetre_principale` »
**Durée tenue** : 3 h (estimation de la fiche : 3 h)

---

## 1. Ce qui change, en une phrase

La barre latérale sombre de 232 px disparaît ; une barre de navigation de 62 px ferme la fenêtre en
bas, avec cinq destinations (icône au-dessus du mot). Les pages gagnent la largeur exacte de l'ancienne
barre, et la pile de pages ne bouge pas : `afficher_page(0..4)` n'a pas été touché.

## 2. Le composant

| Point | Décision | Pourquoi |
|---|---|---|
| Fichiers | `src/ui/widgets/barre_navigation.h/.cpp` | même rangement que `barre_filtres` : un widget qui n'est pas une page va dans `widgets/` |
| Classe | `BarreNavigation : QFrame`, `objectName = "barreNavigation"` | le QSS s'accroche à l'objet, pas à un type |
| Hauteur | **62 px**, `setFixedHeight` | 22 px d'icône + un mot + les marges : assez pour la cible tactile, assez peu pour ne pas manger une ligne de tableau |
| API | `ajouter_destination(texte, page, icone)`, `set_page_courante(page)`, `nombre_destinations()` | la fenêtre déclare les destinations, elle ne fabrique aucun bouton |
| Signal | `destination_demandee(int page)` | **le composant ne connaît aucune page** ; il annonce, la fenêtre décide |
| État | `QButtonGroup` exclusif | deux destinations ne peuvent pas être actives à la fois, et recliquer sur l'active ne la décoche pas |
| Clavier | `Tab` d'une destination à l'autre ; **flèches ←/→**, `Home`/`Fin` pour balayer | Qt ne gère pas les flèches sur un `QToolButton` ; la barre s'en charge, et **déplace le focus sans activer** (sinon maintenir la flèche ferait défiler les cinq pages) |
| Focus visible | anneau de 2 px `@accent-clair` sur `:focus` | critère 6 du chantier : le clavier doit se voir |
| État actif | fond `@accent-clair` + texte et icône `@accent` | **deux** signaux, pas un : la couleur seule serait invisible en noir et blanc |
| Jetons | `Jetons::Espace`, `Jetons::Typo`, `@rayon-bouton`, `@focus-anneau` | aucun pixel en clair, comme le reste du socle |

Les cinq icônes existaient déjà (`Icones::Nom::Comptes`, `Transactions`, `Budgets`, `Categories`,
`Reglages`) : le composant les prend **en deux états** (`Icones::deux_etats`, gris / accent) plutôt
que d'ajouter un filtre de couleur à l'exécution.

## 3. Ce que la fenêtre fait, et ne fait plus

- `construire_barre_laterale()` : **supprimée** (47 lignes), avec `ajouter_navigation()`.
- `construire_barre_navigation()` : **ajoutée** — c'est le **seul** endroit où « libellé → index de
  page » est écrit. `afficher_page()` ne relit pas cette table : elle se contente de cocher la bonne
  entrée.
- La grille passe de `QHBoxLayout` (latérale | colonne) à `QVBoxLayout` (colonne de contenu ; barre).
- `afficher_page(0..4)` : **inchangés**. La ligne qui cochait `m_boutons_navigation` devient
  `m_barre_navigation->set_page_courante(index)`.
- La **marque** (« Ca$hfl00d · gestion de budget ») et le pied (« Version 0.7 — MVP ») vivaient dans
  la barre latérale. La marque remonte dans l'en-tête, en micro-typographie
  (`QLabel#marqueFenetre`). Le pied disparaît : la barre d'état dit déjà le chemin de la base et la
  version du schéma, et un second numéro de version en bas de fenêtre n'apprenait rien de plus.

## 4. Les mesures (banc `src/outils/banc_design/captures_ecrans.cpp`, 07/12/2026)

Fenêtre **1100 × 720**, plateforme `offscreen`, même jeu de données dans les deux passages.

| Mesure | Avant (`develop`) | Après (S8a) | Écart |
|---|---|---|---|
| Barre latérale | présente, **232 px** | **absente** | −232 |
| Barre de navigation du bas | absente | présente, **62 px**, 5 destinations | +62 |
| Largeur de la pile de pages | **804 px** | **1 036 px** | **+232** |
| Tableau des budgets — viewport | 802 px | 1 034 px | +232 |
| Tableau des budgets — entêtes | 807 px | 807 px | 0 |
| Tableau des budgets — défilement horizontal max | **5** | **0** | **−5** |
| Pages ouvertes par la navigation | 5 / 5 | 5 / 5 | — |

Fenêtre **minimale, 960 × 600** (mesure complémentaire, `mesures/apres_960.txt`) : pile de **896 px**,
tableau des budgets **894 px pour 807 px d'entêtes, défilement max 0**.

### Deux chiffres de la fiche qui ne se retrouvent pas tels quels

La fiche annonce « 880 → 1 100 px » et « le tableau demande 1 029 px pour un viewport de 802 px ». Le
banc mesure **804 → 1 036** et **807 px demandés pour 802 disponibles**. L'écart n'est pas un défaut
du lot, c'est une convention de comptage différente :

- **880 / 1 100** : la fiche compte la largeur **de la fenêtre privée de la barre latérale**
  (1100 − 232 = 868, arrondi à 880) ; le banc compte la largeur **réellement reçue par la pile de
  pages**, marges de 32 px comprises (1100 − 232 − 64 = 804). Le gain mesuré est le même, **+232 px**,
  soit exactement la largeur de la barre supprimée.
- **1 029 px** : ce chiffre n'est pas reproduit. Le tableau demande **807 px** sur cette machine et
  cette police ; à 802 px de viewport il débordait de **5 px** — d'où la barre de défilement visible
  sur la capture d'avant, et son absence sur celle d'après.

**Conséquence pour S8c** : la condition posée par la fiche (« vérifier d'abord que la barre du bas
suffit, sinon seulement fusionner en une colonne 320 / 500 ») est remplie — le défilement horizontal
est à **0** dès 1100 px **et** à la fenêtre minimale. **La fusion de colonnes n'est pas nécessaire.**
S8c devient donc un lot de constat et de fermeture de M8U-5, pas un lot de redessin du tableau.

## 5. Les preuves

| Contrôle | Résultat |
|---|---|
| Application reconstruite depuis zéro (`/tmp/b9`) | **0 erreur / 0 avertissement** |
| `tests/tests.pro` (cœur, non touché) | **423 PASS / 0 FAIL** |
| Pilote R-01 à R-26 sur la branche | **21 PASS / 4 FAIL** — R-09, R-10, R-11, R-17, **identiques à `develop`** |
| Pages ouvertes par la barre | **5 / 5**, entrée active correcte après le parcours |
| Captures | `captures/avant/` et `captures/apres/`, 5 écrans chacun, 1100 × 720 |

Le pilote donne **exactement** les mêmes verdicts que `develop` : S8a ne corrige rien et ne casse
rien. R-10, R-11 et R-17 restent en FAIL sur cette branche parce que le correctif `DEF-FILTRES-01`
n'y est pas — il vit sur sa propre branche et se fusionne avant.

## 6. Ce que S8a ne fait pas (et qui reste à S8b / S8c)

- **Marges, densité, titres, états vides** : S8b, une page par commit.
- **Le tableau des budgets** : plus de défilement horizontal (mesuré), mais ses colonnes n'ont pas
  été redessinées ; la fusion « 320 / 500 » reste **non faite, et non nécessaire**.
- **Le `setMinimumSize(960, 600)`** n'a pas bougé : à cette taille, la pile reçoit 896 px, ce qui
  suffit. S8b dira si les marges doivent changer.
- **Les captures de référence annotées** (Pinterest, YNAB, Linear) demandées par la fiche ne sont pas
  dans ce lot : elles servent aux maquettes de S8b, pas au composant.
