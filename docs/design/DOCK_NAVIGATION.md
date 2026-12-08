# Le dock de navigation — portage Qt du `<Dock />` de React Bits

**Lot** : S8a-v2 (révision de la barre du bas) · **Branche** : `feat/design-01b-dock-navigation`
**Base** : `develop` = `671e141` (contient S8a et `DEF-FILTRES-01`)

---

## 1. Pourquoi ce document

Le composant fourni est du **React + TypeScript + Tailwind** : un composant de navigateur. Ce
dépôt est une application **Qt 5.15 Widgets** qui doit compiler chez le professeur sans une seule
dépendance de plus. Il n'y a donc pas de « import » possible : il y a un **portage**, geste par
geste, et c'est ce que ce document décrit.

Rien n'est caché : pour chaque comportement du composant d'origine, il y a une ligne qui dit
**porté**, **porté autrement**, ou **non porté** — et pourquoi.

## 2. Le composant d'origine, geste par geste

| # | Comportement du `<Dock />` | État | Comment c'est fait ici |
|---|---|---|---|
| 1 | **Grossissement** : chaque tuile tend vers `base + (peak − base)·cos²(π/2 · d/distance)` | **porté** | `DockNavigation::cibles()` puis `avancer()`, mêmes formules |
| 2 | **Ressort** par élément : `v = (v + h·k·(cible − s)) / (1 + h·c + h²·k)` | **porté** | identique, `k = raideur/masse`, `c = amortissement/masse`, 240 sous-pas par seconde |
| 3 | **Boucle d'animation** qui s'arrête au repos | **porté** | `QTimer` à 16 ms, arrêté dès que `|v| < 0,01` et `|cible − s| < 0,01` sur tous les éléments |
| 4 | **Tuiles** : dégradé vertical, liseré, reflet du haut, ombre portée | **porté** | `paintEvent` : `QLinearGradient`, deux traits de 1 px, halo en 3 passes |
| 5 | **Panneau translucide** (verre) | **porté autrement** | `QColor(fondSurface)` à 80 % + liseré. Le `backdrop-blur` de Tailwind n'a pas d'équivalent en Qt Widgets : le flou d'arrière-plan n'existe pas hors QML. Le panneau reste translucide, donc le fond se devine. |
| 6 | **Arrondi** piloté par `roundness` (0 → carré, 1 → cercle) | **porté** | `rayon = taille × arrondi × 0,5`, tuiles ET panneau |
| 7 | **Étiquette** au survol (bulle qui flotte au-dessus) | **porté** | petite fenêtre sans cadre (`EtiquetteDock`), opacité animée en 120 ms. Elle vit dans sa **propre fenêtre** : un enfant de widget ne peut pas peindre hors de sa géométrie, alors que le composant web, si. |
| 8 | **Point de l'élément actif** | **porté** | disque de 4 px sous la tuile, teinté d'accent |
| 9 | **Pastilles** (`badge`) : nombre ou point | **porté et branché** | `Element::pastille` ; depuis S8a-v3, la destination **Budgets** porte le nombre de budgets dépassés (ou un point si un budget approche de son plafond). `FenetrePrincipale::rafraichir_pastilles()` le recalcule sur `budgets_modifies`, `transactions_modifiees`, `comptes_modifies` et `donnees_reinitialisees` — aucune minuterie. |
| 10 | **Rebond au clic** (gravité déduite de la hauteur et de la durée) | **porté** | `sauter()` : `g = 8h/T²`, `v₀ = g·T/2`, restitution 0,36 — les constantes du fichier d'origine |
| 11 | **Enfoncement** (`brightness(0.75)` à l'appui) | **non porté** | Qt ne donne pas d'état « appuyé » à un widget peint à la main sans intercepter `mousePress/Release` sur chaque case. Non prioritaire ; l'anneau de focus et le saut signalent déjà le clic. |
| 12 | **Menu contextuel** (clic droit, touche Menu, appui long) avec sous-menus, coches, raccourcis, séparateurs | **porté, sauf l'appui long** | `QMenu` construit depuis `Dock::LigneMenu` (récursif). L'appui long est un geste tactile : il n'a pas de sens sur un poste de bureau. |
| 13 | **Clavier** : flèches, `Home`/`Fin`, `Menu`, `Maj+F10`, `Échap` | **porté** | filtres d'événements sur les cases ; `Entrée`/`Espace` restent gérés par `QToolButton` |
| 14 | **Accessibilité** : chaque case est un vrai bouton | **porté** | les cases sont de **vrais `QToolButton`** (nom d'objet `boutonDestination`), transparents mais focusables et lisibles par un lecteur d'écran |
| 15 | **`autoHide`** : le dock se retire et revient quand le pointeur approche du bord | **non porté** | dans une application de gestion, une navigation qui disparaît est une navigation qu'on cherche. Le réglage existe dans le composant d'origine, il n'a pas été repris ; le câbler serait 30 lignes de plus dans `Dock` (une animation de `pos()`), à faire si tu le veux. |
| 16 | **`position`** : bas / haut / gauche / droite | **non porté** | seule la position `bottom` est implémentée. Le reste demanderait une mise en page verticale et le calcul des débordements sur trois côtés : aucun besoin dans ce produit. |
| 17 | **`fit`** : rétrécit tout si le parent est trop étroit | **porté autrement** | le dock se centre et ne rétrécit pas : à 960 px de large, 5 tuiles de 36 px occupent 220 px. Le rétrécissement du composant web sert aux fenêtres de téléphone. |
| 18 | **`prefers-reduced-motion`** | **non porté** | Qt 5.15 n'expose pas ce réglage système. Un `set_rebond(false)` et un ressort très raide donnent le même effet ; ce n'est pas automatique. |

## 3. Ce que le portage change dans l'application

**Rien dans la fenêtre.** `construire_barre_navigation()` n'a pas bougé d'une ligne pour l'essentiel :
elle déclare toujours cinq destinations et écoute toujours `destination_demandee(int)`. Le dock est
un **détail d'implémentation de `BarreNavigation`**, pas un nouveau contrat.

Ce qui s'ajoute, et qui vient du composant :

- **un menu par destination** (clic droit sur une tuile, ou touche Menu quand elle a le focus) :
  « Nouveau compte », « Nouvelle opération », « Effacer les filtres », « Sauvegarder la base… »…
  Ces gestes **existent déjà** dans la barre de menu ; ils appellent les mêmes méthodes
  (`nouveau()`, `supprimer_selection()`, `effacer_filtres()`, `sauvegarder_base()`,
  `reinitialiser_donnees()`). Aucun comportement nouveau, seulement un chemin de plus.
- **le grossissement**, l'étiquette, le point actif, le saut.

## 4. Les mesures

Banc `src/outils/banc_design/captures_ecrans.cpp`, fenêtre **1100 × 720**, `offscreen`, même jeu de
données dans les trois passages.

| Mesure | `develop` avant S8a | S8a (barre plate) | S8a-v2 (dock) | S8a-v3 (retouches) |
|---|---|---|---|---|
| Barre latérale | 232 px | absente | absente | **absente** |
| Barre du bas — hauteur | — | 62 px | 88 px | **121 px** |
| Pile de pages — largeur | 804 px | 1 036 px | 1 036 px | **1 036 px** |
| Budgets — défilement horizontal max | 5 | 0 | 0 | **0** |
| Pages ouvertes par la navigation | 5 / 5 | 5 / 5 | 5 / 5 | **5 / 5** |
| Grossissement au survol (5 tailles) | — | — | 40,6 / 47,0 / 50,0 / 47,0 / 40,6 | **56,8 / 68,0 / 76,0 / 68,0 / 56,0** |
| Étiquette au survol | — | — | 77 × 26 px, visible | **144 × 41 px**, visible |
| Étiquette après un clic | — | — | absente | **visible, puis effacée à 1,6 s** |
| Pastille de notification | — | — | dessinée, jamais posée | **« 1 » sur Budgets** (budget dépassé) |

**S8a-v3 est une retouche demandée par Stane le 07/12** : les tuiles étaient trop petites, trop
serrées, collées au bas de la fenêtre, l'étiquette illisible et la pastille inutilisée. Les nombres
du tableau § 5 sont le résultat de cette retouche ; la référence est la capture du composant
`Dock` de React Bits (tuile 72 / écart 14 / pastille rouge cerclée / séparateur), ramenée à un
écran de 1 100 × 720.

**Le grossissement est mesuré, pas supposé** : le banc pose le survol sur la destination 2, attend
500 ms que le ressort se pose, puis lit `DockNavigation::taille_element(i)` pour les cinq. La tuile
survolée atteint exactement les 50 px demandés, ses voisines 47, et les extrémités 40,6 — une
courbe en cloche, comme le composant d'origine.

**Ce que le dock coûte, et ce qu'il coûte de plus depuis S8a-v3** : 121 px, soit **+33 px** par
rapport à la barre plate de S8a (62) et **+12 px** par rapport au dock de S8a-v2 (109 px à réglages
égaux). Ces 12 px ont été payés deux fois moins cher qu'ils n'auraient dû l'être : le saut est
passé de 0,40 à 0,18 de la tuile (13 px au lieu de 30) et la réserve d'ombre de 12 à 7 px. Le
reste est du panneau (60 → 74) et de la tuile (36 → 56), c'est-à-dire exactement ce que la
retouche demandait. **Si S8b manque de hauteur, c'est ici qu'il faut regarder** : `set_rebond(false)`
rend 13 px, et la marge du bas est réglable seule (`set_marge_bas`).

## 5. Les réglages, et où ils vivent

Tous les nombres sont dans `BarreNavigationMesures` (`barre_navigation.h`) — un seul endroit :

| Nom | Valeur | Rôle |
|---|---|---|
| `TAILLE_BASE_PX` | 56 | tuile au repos (36 avant la retouche : « trop petits ») |
| `GROSSISSEMENT_PX` | 76 | tuile sous le pointeur (56 × 1,36, le rapport de la référence) |
| `PANNEAU_PX` | 74 | épaisseur du panneau |
| `ECART_PX` | 18 | espace entre deux tuiles (10 avant : « trop collés ») |
| `MARGE_INTERNE_PX` | 16 | air entre le bord du panneau et la première tuile |
| `MARGE_BAS_PX` | 16 | le dock ne touche pas le bas de la fenêtre |
| `ICONE_PX` | 36 | icône dessinée à la taille maximale puis réduite (jamais agrandie) |

Deux autres nombres vivent dans `dock.cpp`, parce qu'ils font partie du dessin et non du réglage :
`HOP` (0,18 : la hauteur du saut, en fraction de la tuile) et la réserve d'ombre (7 px). Le trait de
séparation n'a pas de tuile : sa case fait 2 px (`LARGEUR_SEPARATEUR`), sinon il volait un
emplacement complet et laissait un trou de deux tailles avant « Réglages ».

Le ressort (`0,1 / 150 / 12`), l'arrondi (`0,5`), la distance (`150` px) et le rebond (`true`) sont
posés dans le constructeur de `BarreNavigation`, aux mêmes valeurs que le composant d'origine.

## 6. Ce que ce portage ne fait pas, et l'assume

- **Pas de flou d'arrière-plan.** Le verre du composant web s'appuie sur `backdrop-filter`, que Qt
  Widgets n'a pas. Le panneau est translucide, pas flouté.
- **Pas de `autoHide`, pas de position haut/gauche/droite, pas d'appui long, pas de modèle réduit
  automatique.** Les raisons sont dans le tableau du § 2, ligne par ligne.
- **Pas de fichier `.qrc`, pas de dépendance nouvelle.** Le dock ne se sert que de QtWidgets, des
  jetons (`Jetons::`) et du thème (`Theme::`) : la règle « aucune couleur hors de theme.cpp » tient.
