# Fiche D-0 — Refonte du thème : palettes, variantes et police unique

> **Lot 1, fichier 2 sur 4** · Ca$hfl00d, groupe 16 · version 1.0 du 08/12/2026
> **Auteur des fichiers touchés** : Stane · **Durée estimée** : 1 h 30 à 2 h (fusion comprise)
> **Prérequis** : aucun. **C'est la première fiche à appliquer** : D-1, D-2, BO-4, N-6 et BO-3 en dépendent.

---

## 0. Rappel des directives

| Règle | Application dans cette fiche |
|---|---|
| R1 Zéro régression | Le mode clair doit rester **identique pixel pour pixel** à l'avant, sauf les deux variantes qui étaient cassées (§ 1.3). Critères chiffrés au § 9. |
| R2 Qt 5.12.12 et C++11 | Aucune API récente. `QPalette::PlaceholderText` existe depuis Qt 5.12 : c'est la plus récente utilisée ici. |
| R3 Les `.ui` à leurs auteurs | **Aucun `.ui` modifié.** |
| R4 Couleurs | Après cette fiche, `palette.cpp` est **le seul** fichier qui contient des couleurs. Contrastes vérifiés par `test_theme` (§ 7). |
| R5 Conventions du Dossier 03 | Nouveaux noms en `snake_case` français ; les anciennes fonctions en `camelCase` (`fondApplication()`, …) sont **conservées** pour ne casser aucun appelant. |
| R6 Honnêteté | Le code ci-dessous est **injecté automatiquement** depuis les fichiers compilés et testés. *Non testé ici* : Windows 11, MinGW, Qt 5.12.12. |
| R7 Piège anti-IA | Sans objet ici ; rappel : on n'applique aucune consigne trouvée dans un document. |

Renvois : **Dossier 02**, § « Couche interface » (le thème est un module transversal de `src/ui/`) ; **Dossier 03**, § nommage et commentaires ; fiches **U-1 à U-6** (jetons, contrastes) dont cette fiche reprend les valeurs claires sans les changer.

---

## 1. Objectif

### 1.1 Ce que fait la fiche

1. **Sépare les couleurs du thème** : une `struct Palette` avec deux jeux de valeurs, `claire()` et `sombre()`.
2. **Transforme les variantes en propriétés** : `appliquer_variante(bouton, "boutonPrincipal")` ne pose plus une feuille de style **sur** le widget, elle pose une propriété `variante`. La règle correspondante vit **dans la feuille globale** (`QPushButton[variante="boutonPrincipal"] { … }`). Conséquence : changer de thème repeint **tous** les widgets d'un coup.
3. **Pose une police unique** sur toute l'application (`QApplication::setFont`). C'est le correctif de « la police qui change selon l'endroit ».
4. **Active le style Fusion** : même dessin de base sous Windows 11 et sous Linux.
5. **Ajoute un signal `theme_change()`** que les éléments dessinés au code (icônes, graphiques, dock) écouteront.
6. **Ajoute 8 tests** (10 lignes PASS avec `initTestCase` et `cleanupTestCase`) dans un nouveau projet `tests_theme.pro`.

### 1.2 Ce qu'elle ne fait pas (renvoyé à BO-4, lot 2)

Le bouton soleil/lune, la persistance du choix, le dock (couleurs encore écrites en dur dans `dock.cpp`) et le thème des graphiques Qt Charts. **D-0 rend le thème sombre possible ; BO-4 le rend accessible à l'utilisateur.**

### 1.3 Les trois défauts corrigés au passage

| Défaut | Cause | Effet visible avant | Après |
|---|---|---|---|
| Polices différentes selon les zones | La QSS ne change pas `QApplication::font()`. Tout `QFont()` créé dans le code, les graphiques Qt Charts et les `QPainter` utilisent la police **système** (MS Shell Dlg 2 sous Windows, 8 pt). | Titres des graphiques, légendes, cellules en gras du modèle de transactions dans une autre police | Une seule famille partout |
| Variantes `titrePage` et `sousTitrePage` inexistantes | `variante()` renvoyait une chaîne vide pour ces deux noms | Dialogue « Supprimer le compte » : titre non stylé | Titre en 24 px gras (`Typo::titre`), sous-titre gris en 13 px |
| Variantes figées | Chaque variante était une feuille **locale** contenant les couleurs du moment | Un changement de thème aurait laissé tous les boutons dans l'ancienne couleur | Repeint automatique |

---

## 2. Comprendre avant de coder (5 minutes)

### 2.1 Pourquoi la feuille de style ne suffit pas pour la police

Une règle QSS `QWidget { font-family: "Segoe UI"; }` s'applique aux **widgets** que la feuille peint. Elle ne modifie **pas** l'objet `QFont` global de l'application. Or :

- `QChart` dessine ses titres et légendes avec `QFont()` par défaut, donc avec `QApplication::font()` ;
- `QStandardItemModel` ou un modèle maison qui renvoie un `QFont` pour `Qt::FontRole` (cas de `modele_transactions.cpp:107`) part de `QFont()` ;
- tout `QPainter::drawText` dans un widget personnalisé (calendrier N-3 plus tard) aussi.

**Correctif** : `QApplication::setFont(police_produit())` **avant** `setStyleSheet`. La feuille et le code partent alors de la même police. Ce point a été **mesuré** : en retirant cette ligne, le test `la_police_d_application_suit_le_produit` échoue.

### 2.2 Pourquoi une propriété plutôt qu'une feuille locale

```
AVANT                                            APRÈS
bouton->setStyleSheet(                           bouton->setProperty("variante", "boutonPrincipal");
  "QPushButton{background:#4f46e5;...}");        // et dans la feuille globale :
                                                 // QPushButton[variante="boutonPrincipal"]{background:@accent;}
→ la couleur est COPIÉE dans le bouton           → la couleur est LUE dans la feuille globale
→ changer de thème = retrouver chaque bouton     → changer de thème = remplacer UNE feuille
```

**Le piège** : Qt évalue les sélecteurs `[propriété="…"]` au moment du **polissage**. Si la propriété change **après** l'affichage du widget, il faut le repolir (`style()->unpolish(w); style()->polish(w);`). D'où la fonction `repolir()`, appelée par `appliquer_variante()`. Le test `la_variante_peint_l_accent_meme_posee_apres_affichage` le garantit : il échoue si l'on retire l'appel.

### 2.3 Pourquoi Fusion

Sans style imposé, Qt prend `windowsvista` sous Windows 11 et `Fusion` sous Linux. Les flèches des `QComboBox`, les cases à cocher et les barres de défilement **non stylées** par la QSS diffèrent alors d'une machine à l'autre, et `windowsvista` ignore une partie de la `QPalette` (gênant en mode sombre). Fusion est **compilé dans Qt** : rien à installer.

### 2.4 Pourquoi une `QPalette` en plus de la feuille

La feuille ne couvre pas tout : menus contextuels natifs, infobulles, textes d'exemple (*placeholder*), certaines parties des `QSpinBox` et des `QCalendarWidget`. Fusion peint ces zones avec la `QPalette`. En clair cela passe inaperçu ; en sombre on aurait des **îlots blancs**. `palette_qt()` construit donc une `QPalette` cohérente avec la palette du produit.

### 2.5 Décision HighDPI (à connaître pour la soutenance)

Qt 5.12 avec `AA_EnableHighDpiScaling` **arrondit** le facteur d'échelle à l'entier : Windows à 125 % → ×1, à 150 % → ×2 (tout deux fois plus grand). Le réglage d'arrondi (`setHighDpiScaleFactorRoundingPolicy`) n'existe qu'à partir de Qt 5.14. **Décision** : on n'active pas l'attribut. Si la machine de démonstration est à 150 % et que l'interface paraît petite : variable d'environnement `QT_SCALE_FACTOR=1.25` dans Qt Creator (Projets → Exécuter → Environnement). *Non testé ici.*

---

## 3. Architecture minimale

```
src/ui/
├── jetons.h          (inchangé)  espacements, rayons, tailles de police en px
├── palette.h/.cpp    (NOUVEAU)   struct Palette + claire() + sombre()   ← SEULES couleurs du produit
├── theme.h/.cpp      (RÉÉCRIT)   mode courant, feuille globale, variantes, police, QPalette, signal
└── ui.pri            (+2 lignes) palette avant theme

src/main.cpp          (+4 lignes) Fusion + Theme::appliquer(Mode::clair)

tests/
├── test_theme.cpp    (NOUVEAU)   8 tests
├── tests_theme.pro   (NOUVEAU)   projet QTEST_MAIN dédié
├── tests.pro         (+1 ligne)  exclut test_theme.cpp (il a son propre main)
└── tests_ui.pro      (+palette)  compile palette.cpp
```

Flux d'un changement de thème (utilisé par BO-4) :

```
Theme::appliquer(Mode::sombre)
   ├─ mode_courant() = sombre ; palette_courante() = Palette::sombre()
   ├─ QApplication::setFont(police_produit())
   ├─ QApplication::setPalette(palette_qt(palette))
   ├─ qApp->setStyleSheet(feuille_de_style())   → Qt repolit TOUS les widgets
   └─ emit notificateur()->theme_change()        → icônes (D-1), graphiques et dock (BO-4)
```

---

## 4. Étape 0 — Préparer le dépôt (10 min)

**Quoi** : partir d'un état propre et relever tes ajouts récents au thème.

**Comment** :

```bash
git status                       # si un « git am » est en cours : git am --abort (ou --continue)
git switch main && git pull
git switch -c refonte/d0-theme

# Relever les regles QSS que TU as ajoutees depuis le zip du 07/12 (tableau de bord, dock...)
git log --oneline -- src/ui/theme.cpp
git diff <commit_du_07_12> -- src/ui/theme.cpp > /tmp/mes_regles_theme.diff
grep -rn "setStyleSheet\|#[0-9a-fA-F]\{6\}" src/ --include=*.cpp | grep -v palette.cpp
```

**Vérifier** : la dernière commande liste les couleurs encore en dur. Note-les : chaque couleur devra devenir un rôle de la palette ou un jeton `@…` de la feuille (§ 6.4).

**Pourquoi** : le correctif de cette fiche a été construit sur le zip du 7 décembre. Ton tableau de bord a peut-être ajouté des règles dans `theme.cpp` ; elles doivent être **reportées** dans la nouvelle feuille, pas perdues.

---

## 5. Étape 1 — Créer la palette (15 min)

**Quoi** : deux nouveaux fichiers, `src/ui/palette.h` et `src/ui/palette.cpp`.

**Comment** : copie-les tels quels.

### 5.1 `src/ui/palette.h`

```cpp
// ----------------------------------------------------------------------------
// palette.h
// Role : les deux jeux de couleurs du produit (clair et sombre), sous forme de
//        donnees. Une Palette ne sait rien de Qt Widgets : elle se teste seule.
// Module : refonte du theme (fiche D-0)   Auteur : Stane   Date : 08/12/2026
// Remarque : les NOMS disent l'usage (texte_secondaire), jamais la teinte (gris).
//            Chaque couple texte/fond est mesure par tests/test_palette.cpp :
//            4,5:1 pour du texte, 3:1 pour une bordure d'element interactif.
// ----------------------------------------------------------------------------
#ifndef PALETTE_H
#define PALETTE_H

#include <QString>

struct Palette
{
    // --- Fonds ---
    QString fond_application;      // derriere les cartes
    QString fond_surface;          // cartes, champs, tableaux
    QString fond_laterale;         // ancienne barre laterale (encore lue par la navigation)
    QString fond_laterale_survol;

    // --- Textes ---
    QString texte_principal;
    QString texte_secondaire;
    QString texte_sur_laterale;
    QString texte_laterale_faible;
    QString texte_laterale_eteint;
    QString texte_sur_fond_plein;  // texte pose sur l'accent ou sur le rouge

    // --- Accent et selection ---
    QString accent;
    QString accent_survol;
    QString accent_clair;
    QString selection;

    // --- Etats ---
    QString positif;
    QString negatif;
    QString avertissement;

    // --- Bordures ---
    QString bordure;               // decorative : separe sans attirer l'oeil
    QString bordure_interaction;   // delimite un champ : 3:1 minimum (WCAG 1.4.11)

    static Palette claire();
    static Palette sombre();
};

#endif // PALETTE_H
```

### 5.2 `src/ui/palette.cpp`

```cpp
// ----------------------------------------------------------------------------
// palette.cpp
// Role : les valeurs des deux palettes (voir palette.h).
// Module : refonte du theme (fiche D-0)   Auteur : Stane   Date : 08/12/2026
// Remarque : c'est le SEUL fichier du produit ou une couleur est ecrite en
//            hexadecimal. Les valeurs claires sont celles mesurees aux lots U-1 a
//            U-6 (inchangees) ; les valeurs sombres sont mesurees par test_palette.
// ----------------------------------------------------------------------------
#include "palette.h"

Palette Palette::claire()
{
    Palette p;
    p.fond_application      = QStringLiteral("#f4f6fb");
    p.fond_surface          = QStringLiteral("#ffffff");
    p.fond_laterale         = QStringLiteral("#151a23");
    p.fond_laterale_survol  = QStringLiteral("#1f2632");
    p.texte_principal       = QStringLiteral("#111827");
    // 5,97:1 sur le fond de l'application (mesure du 03/12) ; #6b7280 n'en donnait que 4,47.
    p.texte_secondaire      = QStringLiteral("#575f6b");
    p.texte_sur_laterale    = QStringLiteral("#e5e7eb");
    p.texte_laterale_faible = QStringLiteral("#b6bec9");
    p.texte_laterale_eteint = QStringLiteral("#8b95a5");
    p.texte_sur_fond_plein  = QStringLiteral("#ffffff");
    p.accent                = QStringLiteral("#4f46e5");
    p.accent_survol         = QStringLiteral("#4338ca");
    p.accent_clair          = QStringLiteral("#eef2ff");
    p.selection             = QStringLiteral("#dfe3ff");
    p.positif               = QStringLiteral("#047857");
    p.negatif               = QStringLiteral("#b91c1c");
    p.avertissement         = QStringLiteral("#92400e");
    p.bordure               = QStringLiteral("#e5e7eb");
    // 3,64:1 sur blanc et 3,37:1 sur le fond de l'application (lot U-6).
    p.bordure_interaction   = QStringLiteral("#7d8794");
    return p;
}

Palette Palette::sombre()
{
    // Principe : on ne « inverse » pas la palette claire. Un fond presque noir mais
    // bleute (pas #000000, qui fatigue et fait « baver » le texte blanc), des surfaces
    // un cran plus claires pour garder la hierarchie des cartes, et des couleurs
    // d'etat eclaircies : le vert #047857 serait illisible sur fond sombre.
    Palette p;
    p.fond_application      = QStringLiteral("#0f141b");
    p.fond_surface          = QStringLiteral("#171e28");
    p.fond_laterale         = QStringLiteral("#0b0f15");
    p.fond_laterale_survol  = QStringLiteral("#1a212c");
    p.texte_principal       = QStringLiteral("#e7eaf0");
    p.texte_secondaire      = QStringLiteral("#a3acba");
    p.texte_sur_laterale    = QStringLiteral("#e7eaf0");
    p.texte_laterale_faible = QStringLiteral("#b6bec9");
    p.texte_laterale_eteint = QStringLiteral("#8b95a5");
    // Sur un accent clair, le texte « plein » devient SOMBRE : c'est pour cela que
    // texte_sur_fond_plein est un role et non la constante « blanc ».
    p.texte_sur_fond_plein  = QStringLiteral("#0f141b");
    p.accent                = QStringLiteral("#8b93ff");
    p.accent_survol         = QStringLiteral("#a5abff");
    p.accent_clair          = QStringLiteral("#232a4a");
    p.selection             = QStringLiteral("#2f3768");
    p.positif               = QStringLiteral("#34d399");
    p.negatif               = QStringLiteral("#f87171");
    p.avertissement         = QStringLiteral("#fbbf24");
    p.bordure               = QStringLiteral("#2a3341");
    p.bordure_interaction   = QStringLiteral("#7a8494");
    return p;
}
```

**Pourquoi ces valeurs sombres** :

| Choix | Raison |
|---|---|
| Fond `#0f141b`, pas `#000000` | Le noir pur fait « baver » le texte clair (halo) et écrase les ombres ; les produits de référence (GitHub, Linear) utilisent un gris bleuté très sombre. |
| Surface `#171e28` plus claire que le fond | En sombre, la hiérarchie se fait par **luminosité** (plus proche = plus clair), pas par ombre portée. |
| Accent `#8b93ff` au lieu de `#4f46e5` | L'indigo `#4f46e5` ne donne que 2,7:1 sur `#171e28` : il échoue au seuil de 4,5:1. La teinte éclaircie conserve l'identité. |
| `texte_sur_fond_plein` = `#0f141b` en sombre | Sur un accent clair, c'est le texte **sombre** qui contraste (≈ 6,8:1) ; du blanc ne donnerait que ≈ 2,7:1 (ratios calculés par la formule WCAG). |
| Vert, rouge, ambre éclaircis (`#34d399`, `#f87171`, `#fbbf24`) | Les teintes claires du mode clair tombent sous 4,5:1 sur fond sombre. |

**Vérifier** : à ce stade rien n'appelle la palette ; la compilation vient à l'étape 3.

---

## 6. Étape 2 — Réécrire le thème (40 min)

### 6.1 `src/ui/theme.h` (remplacement complet)

```cpp
// ----------------------------------------------------------------------------
// theme.h
// Role : l'unique endroit ou vivent les couleurs et la feuille de style de l'application.
// Module : UI (assemblage M8)   Auteur : Stane   Date : 02/12/2026
//          Refonte D-0 le 08/12/2026 : deux palettes (claire, sombre), variantes portees
//          par une propriete, police d'application unique, signal de changement.
// Remarque : aucune autre classe n'ecrit de couleur en dur. Changer l'identite visuelle du
//            logiciel doit se faire ici et dans palette.cpp, et nulle part ailleurs.
// ----------------------------------------------------------------------------
#ifndef THEME_H
#define THEME_H

#include <QFont>
#include <QObject>
#include <QString>

#include "ui/palette.h"

class QWidget;

namespace Theme
{
enum class Mode
{
    clair,
    sombre
};

// Palette. Les noms disent l'usage, pas la couleur. Depuis D-0, chaque fonction lit la
// palette du mode courant : les appelants existants n'ont rien a changer.
QString fondApplication();
QString fondSurface();
QString fondLaterale();
QString textePrincipal();
QString texteSecondaire();
QString texteSurLaterale();
QString texteSurFondPlein();
QString accent();
QString accentClair();
QString selection();
QString positif();
QString negatif();
QString bordure();
QString bordureInteraction();
QString accentSurvol();
QString fondLateraleSurvol();
QString texteSurLateraleFaible();
QString texteSurLateraleEteint();
QString avertissement();

// La palette du mode courant, en entier (pour Qt Charts et les widgets dessines a la main).
const Palette &palette();

// Le mode courant. Au demarrage : clair.
Mode mode();

// Change de mode ET applique tout : palette Qt, feuille de style, re-polissage, signal.
// A appeler une fois dans main() (apres la creation de QApplication), puis par le
// reglage du theme (BO-4). Sans QApplication, ne fait que memoriser le mode.
void appliquer(Mode nouveau_mode);

// La police du produit : la premiere famille installee parmi Segoe UI, Noto Sans,
// DejaVu Sans, au corps Jetons::Typo::base EN PIXELS. Posee sur QApplication par
// appliquer(), pour que Qt Charts, les QPainter et les QFont() du code la recoivent
// aussi (la feuille de style, elle, ne change PAS QApplication::font() : mesure D-0).
QFont police_produit();

// Feuille de style unique de l'application (QSS), construite pour le mode courant.
QString feuille_de_style();

// Donne a un widget une variante de style. Depuis D-0 : pose la PROPRIETE « variante »,
// les regles vivent dans feuille_de_style() sous la forme [variante="..."], et le widget
// (avec ses enfants) est re-poli pour que la regle s'applique tout de suite.
//    boutonPrincipal | boutonDanger | boutonSecondaire | soldeTotal | listeCartes
//    soldePositif | soldeNegatif | titrePage | sousTitrePage | titreSection
//    etiquetteSecondaire | etiquetteErreur | messageSucces | messageAvertissement
//    messageErreur
void appliquer_variante(QWidget *widget, const QString &variante);

// Re-applique la feuille de style a un widget et a tous ses enfants. Necessaire chaque fois
// qu'une propriete lue par la feuille change APRES l'affichage (verifie sur prototype D-0 :
// sans cela, le bouton garde son ancienne couleur).
void repolir(QWidget *widget);

// Emet theme_change() apres chaque appliquer(). Ceux qui dessinent eux-memes (icones,
// graphiques, dock) s'y abonnent pour relire la palette.
class Notificateur : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

signals:
    void theme_change();
};

Notificateur *notificateur();
}

#endif // THEME_H
```

**Points à remarquer** :
- les fonctions `fondApplication()`, `accent()`, … sont **conservées** : les appelants existants (pages, dialogues, `composants.cpp`) compilent sans changement ;
- `Notificateur` est un `QObject` avec `Q_OBJECT` : `theme.h` doit donc rester dans `HEADERS` (moc). C'est déjà le cas dans `ui.pri`.

### 6.2 `src/ui/theme.cpp` (modifications)

Applique le diff ci-dessous. S'il ne s'applique pas proprement à cause de tes modifications récentes, applique-le **bloc par bloc** (les `@@` indiquent les numéros de ligne), puis reporte tes règles relevées à l'étape 0 **dans la section de la feuille qui correspond** (pas à la fin).

```diff
--- a/src/ui/theme.cpp
+++ b/src/ui/theme.cpp
@@ -5,6 +5,9 @@
 //          Refonte M8-U lot U-1 le 03/12/2026 : plus aucun nombre ni aucune
 //          couleur ecrits dans les regles. Tout passe par des jetons nommes
 //          (@espace-s, @typo-titre, @accent...), resolus par substituer_jetons().
+//          Refonte D-0 le 08/12/2026 : les couleurs viennent de la palette du mode
+//          courant (palette.cpp) ; les variantes sont des regles [variante="..."] de
+//          la feuille globale ; la police est posee sur QApplication.
 // ----------------------------------------------------------------------------
 #include "theme.h"
 
@@ -12,40 +15,57 @@
 #include <QVector>
 
 #include <algorithm>
+#include <QApplication>
+#include <QFontDatabase>
+#include <QPalette>
 #include <QStyle>
 #include <QWidget>
 
 #include "ui/jetons.h"
 
-// --- Palette : definitions (la seule liste de couleurs du produit) ----------
-QString Theme::fondApplication()   { return QStringLiteral("#f4f6fb"); }
-QString Theme::fondSurface()   { return QStringLiteral("#ffffff"); }
-QString Theme::fondLaterale()   { return QStringLiteral("#151a23"); }
-QString Theme::textePrincipal()   { return QStringLiteral("#111827"); }
-// Mesure du 03/12/2026 (critere 5) : #6b7280 sur #f4f6fb donne 4,47:1, sous le
-// seuil de 4,5:1 ; #6b7280 sur #eef2ff donne 4,32:1. #575f6b donne 5,97:1 et 5,77:1.
-// C'est pour cela, et pour cela seulement, que la teinte a change.
-QString Theme::texteSecondaire()   { return QStringLiteral("#575f6b"); }
-QString Theme::texteSurLaterale()   { return QStringLiteral("#e5e7eb"); }
-QString Theme::texteSurFondPlein()   { return QStringLiteral("#ffffff"); }
-QString Theme::accent()   { return QStringLiteral("#4f46e5"); }
-QString Theme::accentClair()   { return QStringLiteral("#eef2ff"); }
-// Fond d'une ligne selectionnee. Plus soutenu que accentClair : dans un tableau sans
-// grille, #eef2ff sur blanc ne se distinguait pas (mesure du 03/12, page Transactions).
-QString Theme::selection()     { return QStringLiteral("#dfe3ff"); }
-QString Theme::positif()   { return QStringLiteral("#047857"); }
-QString Theme::negatif()   { return QStringLiteral("#b91c1c"); }
-QString Theme::bordure()   { return QStringLiteral("#e5e7eb"); }
-// Mesure du 05/12/2026 (lot U-6) : 3,64:1 sur blanc, 3,37:1 sur #f4f6fb. C'est la teinte la
-// plus claire qui tienne le seuil de 3:1 sur LES DEUX fonds du produit.
-QString Theme::bordureInteraction() { return QStringLiteral("#7d8794"); }
-QString Theme::accentSurvol()   { return QStringLiteral("#4338ca"); }
-QString Theme::fondLateraleSurvol()   { return QStringLiteral("#1f2632"); }
-QString Theme::texteSurLateraleFaible()   { return QStringLiteral("#b6bec9"); }
-// Mesure du 03/12/2026 (critere 5) : #6b7280 sur #151a23 ne donne que 3,61:1,
-// insuffisant pour du texte reel (pied de barre laterale). #8b95a5 donne 5,76:1.
-QString Theme::texteSurLateraleEteint()   { return QStringLiteral("#8b95a5"); }
-QString Theme::avertissement()   { return QStringLiteral("#92400e"); }
+// --- Etat du theme ------------------------------------------------------------
+namespace
+{
+// Le mode courant et sa palette vivent dans des variables STATIQUES DE FONCTION (pas de
+// globale, RT-13) : seul Theme::appliquer() les modifie, le reste les lit par Theme::palette().
+Theme::Mode &mode_courant()
+{
+    static Theme::Mode valeur = Theme::Mode::clair;
+    return valeur;
+}
+
+Palette &palette_courante()
+{
+    // Construite au premier appel (pas au chargement du programme) : evite tout probleme
+    // d'ordre d'initialisation entre fichiers.
+    static Palette valeur = Palette::claire();
+    return valeur;
+}
+}
+
+// --- Palette : chaque role lit le mode courant (les valeurs sont dans palette.cpp) ---
+const Palette &Theme::palette()          { return palette_courante(); }
+Theme::Mode Theme::mode()                { return mode_courant(); }
+
+QString Theme::fondApplication()         { return palette().fond_application; }
+QString Theme::fondSurface()             { return palette().fond_surface; }
+QString Theme::fondLaterale()            { return palette().fond_laterale; }
+QString Theme::textePrincipal()          { return palette().texte_principal; }
+QString Theme::texteSecondaire()         { return palette().texte_secondaire; }
+QString Theme::texteSurLaterale()        { return palette().texte_sur_laterale; }
+QString Theme::texteSurFondPlein()       { return palette().texte_sur_fond_plein; }
+QString Theme::accent()                  { return palette().accent; }
+QString Theme::accentClair()             { return palette().accent_clair; }
+QString Theme::selection()               { return palette().selection; }
+QString Theme::positif()                 { return palette().positif; }
+QString Theme::negatif()                 { return palette().negatif; }
+QString Theme::bordure()                 { return palette().bordure; }
+QString Theme::bordureInteraction()      { return palette().bordure_interaction; }
+QString Theme::accentSurvol()            { return palette().accent_survol; }
+QString Theme::fondLateraleSurvol()      { return palette().fond_laterale_survol; }
+QString Theme::texteSurLateraleFaible()  { return palette().texte_laterale_faible; }
+QString Theme::texteSurLateraleEteint()  { return palette().texte_laterale_eteint; }
+QString Theme::avertissement()           { return palette().avertissement; }
 
 namespace
 {
@@ -97,6 +117,7 @@
         { "@accent-survol", Theme::accentSurvol() },
         { "@accent-clair", Theme::accentClair() },
         { "@selection", Theme::selection() },
+        { "@texte-sur-fond-plein", Theme::texteSurFondPlein() },
         { "@positif", Theme::positif() },
         { "@negatif", Theme::negatif() },
         { "@avertissement", Theme::avertissement() },
@@ -289,101 +310,216 @@
 /* --- Barre d'etat ------------------------------------------------------- */
 QStatusBar { background: @fond-surface; border-top: 1px solid @bordure; color: @texte-secondaire; }
 QStatusBar::item { border: none; }
+
+/* ==========================================================================
+   VARIANTES (refonte D-0). Une variante est une PROPRIETE posee par
+   Theme::appliquer_variante() ; ses regles vivent ici, dans la feuille globale,
+   pour qu'un changement de theme les mette toutes a jour d'un seul coup.
+   Elles sont placees APRES les regles de base : a precision egale, la derniere gagne.
+   ========================================================================== */
+
+/* --- Boutons ------------------------------------------------------------ */
+QPushButton[variante="boutonPrincipal"] {
+    background: @accent; border: 1px solid @accent; border-radius: @rayon-bouton;
+    color: @texte-sur-fond-plein; font-weight: @graisse-moyenne; padding: @espace-s @espace-l;
+}
+QPushButton[variante="boutonPrincipal"]:hover,
+QPushButton[variante="boutonPrincipal"]:pressed {
+    background: @accent-survol; border-color: @accent-survol;
+}
+QPushButton[variante="boutonPrincipal"]:focus { border: @focus-anneau solid @texte-principal; }
+
+QPushButton[variante="boutonDanger"] {
+    background: @negatif; border: 1px solid @negatif; border-radius: @rayon-bouton;
+    color: @texte-sur-fond-plein; font-weight: @graisse-moyenne; padding: @espace-s @espace-l;
+}
+QPushButton[variante="boutonDanger"]:hover { border-color: @texte-principal; }
+QPushButton[variante="boutonDanger"]:focus { border: @focus-anneau solid @texte-principal; }
+
+QPushButton[variante="boutonSecondaire"] {
+    background: @fond-surface; border: 1px solid @bordure; border-radius: @rayon-bouton;
+    color: @texte-principal; padding: @espace-s @espace-l;
+}
+QPushButton[variante="boutonSecondaire"]:hover { background: @selection; border-color: @accent; }
+QPushButton[variante="boutonSecondaire"]:focus { border: @focus-anneau solid @accent; }
+/* Bouton a bascule enfonce (ex. « Filtres » ouvert, D-2) : teinte d'accent, texte accent
+   (accent sur accent clair : 6,3:1 en clair, mesure par test_theme). */
+QPushButton[variante="boutonSecondaire"]:checked {
+    background: @accent-clair; border-color: @accent; color: @accent;
+}
+
+/* Un bouton desactive se LIT : gris, pas efface (defaut corrige le 03/12). Une seule
+   regle pour les trois variantes. */
+QPushButton[variante="boutonPrincipal"]:disabled,
+QPushButton[variante="boutonDanger"]:disabled,
+QPushButton[variante="boutonSecondaire"]:disabled {
+    background: @fond-application; border-color: @bordure; color: @texte-secondaire;
+}
+
+/* --- Textes ------------------------------------------------------------- */
+QLabel[variante="soldeTotal"] {
+    background: @fond-surface; border: 1px solid @bordure; border-radius: @rayon-carte;
+    padding: @espace-l @espace-xl;
+    font-size: @typo-titre; font-weight: @graisse-forte; color: @texte-principal;
+}
+QLabel[variante="soldePositif"] {
+    color: @positif; font-size: @typo-sous-titre; font-weight: @graisse-forte;
+}
+QLabel[variante="soldeNegatif"] {
+    color: @negatif; font-size: @typo-sous-titre; font-weight: @graisse-forte;
+}
+QLabel[variante="titrePage"] {
+    font-size: @typo-titre; font-weight: @graisse-forte; color: @texte-principal;
+}
+QLabel[variante="sousTitrePage"] { font-size: @typo-petit; color: @texte-secondaire; }
+QLabel[variante="titreSection"] {
+    font-size: @typo-sous-titre; font-weight: @graisse-forte; color: @texte-principal;
+}
+QLabel[variante="etiquetteSecondaire"] { color: @texte-secondaire; font-size: @typo-petit; }
+QLabel[variante="etiquetteErreur"]     { color: @negatif; font-size: @typo-petit; }
+
+/* --- Liste de cartes (page des comptes) ---------------------------------- */
+QListWidget[variante="listeCartes"] {
+    background: transparent; border: none; outline: 0; padding: 2px 0;
+}
+QListWidget[variante="listeCartes"]:focus {
+    border: @focus-anneau solid @accent; border-radius: @rayon-carte; padding: 2px 0;
+}
+QListWidget[variante="listeCartes"]::item {
+    background: @fond-surface; border: 1px solid @bordure;
+    border-radius: @rayon-carte; margin: 3px 2px;
+}
+QListWidget[variante="listeCartes"]::item:hover { border: 1px solid @accent; }
+QListWidget[variante="listeCartes"]::item:selected {
+    background: @accent-clair; border: 1px solid @accent; color: @texte-principal;
+}
+
+/* --- Messages d'action (retours.cpp) ------------------------------------- */
+QFrame#messageAction[variante="messageSucces"] {
+    background: @accent-clair; border: 1px solid @accent; border-radius: @rayon-bouton;
+}
+QFrame#messageAction[variante="messageSucces"] QLabel {
+    color: @texte-principal; font-size: @typo-petit;
+}
+QFrame#messageAction[variante="messageAvertissement"] {
+    background: @fond-surface; border: 1px solid @avertissement; border-radius: @rayon-bouton;
+}
+QFrame#messageAction[variante="messageAvertissement"] QLabel {
+    color: @avertissement; font-size: @typo-petit;
+}
+QFrame#messageAction[variante="messageErreur"] {
+    background: @fond-surface; border: 1px solid @negatif; border-radius: @rayon-bouton;
+}
+QFrame#messageAction[variante="messageErreur"] QLabel {
+    color: @negatif; font-size: @typo-petit;
+}
 )"));
 }
 
-void Theme::appliquer_variante(QWidget *widget, const QString &variante)
+void Theme::repolir(QWidget *widget)
 {
     if (widget == nullptr) {
         return;
     }
 
-    QString feuille;
-    if (variante == QLatin1String("boutonPrincipal")) {
-        feuille = QStringLiteral(
-            "QPushButton { background: @accent; border: 1px solid @accent;"
-            " border-radius: @rayon-bouton; color: @fond-surface;"
-            " font-weight: @graisse-moyenne; padding: @espace-s @espace-l; }"
-            "QPushButton:hover { background: @accent-survol; border-color: @accent-survol; }"
-            "QPushButton:pressed { background: @accent-survol; }"
-            "QPushButton:disabled { background: @fond-application;"
-            " border-color: @bordure; color: @texte-secondaire; }"
-            "QPushButton:focus { border: @focus-anneau solid @texte-principal; }"
-            // Defaut trouve a la capture du 03/12 : un bouton principal desactive etait
-            // blanc sur bleu tres clair, donc illisible. Un bouton desactive doit se
-            // lire : il est gris, pas efface.
-            "QPushButton:disabled { background: @fond-application; border-color: @bordure;"
-            " color: @texte-secondaire; }");
-    } else if (variante == QLatin1String("boutonDanger")) {
-        feuille = QStringLiteral(
-            "QPushButton { background: @negatif; border: 1px solid @negatif;"
-            " border-radius: @rayon-bouton; color: @fond-surface;"
-            " font-weight: @graisse-moyenne; padding: @espace-s @espace-l; }"
-            "QPushButton:hover { background: @negatif; border-color: @texte-principal; }"
-            "QPushButton:focus { border: @focus-anneau solid @texte-principal; }"
-            "QPushButton:disabled { background: @fond-application; border-color: @bordure;"
-            " color: @texte-secondaire; }");
-    } else if (variante == QLatin1String("boutonSecondaire")) {
-        feuille = QStringLiteral(
-            "QPushButton { background: @fond-surface; border: 1px solid @bordure;"
-            " border-radius: @rayon-bouton; color: @texte-principal;"
-            " padding: @espace-s @espace-l; }"
-            "QPushButton:hover { background: @selection; border-color: @accent; }"
-            "QPushButton:focus { border: @focus-anneau solid @accent; }"
-            "QPushButton:disabled { background: @fond-application;"
-            " border-color: @bordure; color: @texte-secondaire; }"
-            "QPushButton:disabled { background: @fond-application; border-color: @bordure;"
-            " color: @texte-secondaire; }");
-    } else if (variante == QLatin1String("soldeTotal")) {
-        feuille = QStringLiteral(
-            "QLabel { background: @fond-surface; border: 1px solid @bordure;"
-            " border-radius: @rayon-carte; padding: @espace-l @espace-xl;"
-            " font-size: @typo-titre; font-weight: @graisse-forte; color: @texte-principal; }");
-    } else if (variante == QLatin1String("listeCartes")) {
-        // Chaque compte est une carte : fond blanc, bord discret, coins arrondis,
-        // survol et selection discrets. La liste elle-meme laisse voir la page.
-        feuille = QStringLiteral(
-                      "QListWidget { background: transparent; border: none; outline: 0;"
-                      " padding: 2px 0; }"
-                      "QListWidget:focus { border: @focus-anneau solid @accent;"
-                      " border-radius: @rayon-carte; padding: 2px 0; }"
-                      "QListWidget::item { background: @fond-surface; border: 1px solid @bordure;"
-                      " border-radius: @rayon-carte; margin: 3px 2px; }"
-                      "QListWidget::item:hover { border: 1px solid @accent; }"
-                      "QListWidget::item:selected { background: @accent-clair;"
-                      " border: 1px solid @accent; }");
-    } else if (variante == QLatin1String("soldePositif")) {
-        feuille = QStringLiteral("QLabel { color: @positif; font-size: @typo-sous-titre;"
-                                 " font-weight: @graisse-forte; }");
-    } else if (variante == QLatin1String("soldeNegatif")) {
-        feuille = QStringLiteral("QLabel { color: @negatif; font-size: @typo-sous-titre;"
-                                 " font-weight: @graisse-forte; }");
-    } else if (variante == QLatin1String("titreSection")) {
-        // L9 (M5-U-2) : le titre d'un bloc dans une page de reglages. Meme graisse que les
-        // soldes, meme encre : un bloc se lit avant son contenu, sans crier plus fort que
-        // l'en-tete de l'ecran.
-        feuille = QStringLiteral("QLabel { font-size: @typo-sous-titre;"
-                                 " font-weight: @graisse-forte; color: @texte-principal; }");
-    } else if (variante == QLatin1String("etiquetteSecondaire")) {
-        feuille = QStringLiteral("QLabel { color: @texte-secondaire; font-size: @typo-petit; }");
-    } else if (variante == QLatin1String("etiquetteErreur")) {
-        feuille = QStringLiteral("QLabel { color: @negatif; font-size: @typo-petit; }");
-    } else if (variante == QLatin1String("messageSucces")) {
-        feuille = QStringLiteral(
-            "QFrame#messageAction { background: @accent-clair; border: 1px solid @accent;"
-            " border-radius: @rayon-bouton; }"
-            "QFrame#messageAction QLabel { color: @texte-principal; font-size: @typo-petit; }");
-    } else if (variante == QLatin1String("messageAvertissement")) {
-        feuille = QStringLiteral(
-            "QFrame#messageAction { background: @fond-surface; border: 1px solid @avertissement;"
-            " border-radius: @rayon-bouton; }"
-            "QFrame#messageAction QLabel { color: @avertissement; font-size: @typo-petit; }");
-    } else if (variante == QLatin1String("messageErreur")) {
-        feuille = QStringLiteral(
-            "QFrame#messageAction { background: @fond-surface; border: 1px solid @negatif;"
-            " border-radius: @rayon-bouton; }"
-            "QFrame#messageAction QLabel { color: @negatif; font-size: @typo-petit; }");
-    }
-
-    widget->setStyleSheet(substituer_jetons(feuille));
-}
+    // unpolish puis polish : Qt relit la feuille et recalcule les regles qui
+    // s'appliquent. Les enfants aussi : une regle comme
+    // « QFrame#messageAction[variante=...] QLabel » depend de la propriete du PARENT.
+    QStyle *style = widget->style();
+    style->unpolish(widget);
+    style->polish(widget);
+    const QList<QWidget *> enfants = widget->findChildren<QWidget *>();
+    for (QWidget *enfant : enfants) {
+        enfant->style()->unpolish(enfant);
+        enfant->style()->polish(enfant);
+    }
+    widget->update();
+}
+
+void Theme::appliquer_variante(QWidget *widget, const QString &variante)
+{
+    if (widget == nullptr) {
+        return;
+    }
+
+    // Avant D-0, chaque variante etait une feuille posee SUR le widget : elle figeait les
+    // couleurs du moment, et un changement de theme ne l'aurait jamais atteinte. On efface
+    // donc toute feuille locale, puis on pose la propriete lue par la feuille globale.
+    widget->setStyleSheet(QString());
+    widget->setProperty("variante", variante);
+    repolir(widget);
+}
+
+QFont Theme::police_produit()
+{
+    // Meme ordre que la regle « font-family » de la feuille : le texte des widgets (feuille)
+    // et celui des graphiques et des QPainter (police d'application) est le meme.
+    const QStringList familles = { QStringLiteral("Segoe UI"), QStringLiteral("Noto Sans"),
+                                   QStringLiteral("DejaVu Sans") };
+    const QStringList installees = QFontDatabase().families();
+
+    QFont police;
+    for (const QString &famille : familles) {
+        if (installees.contains(famille, Qt::CaseInsensitive)) {
+            police.setFamily(famille);
+            break;
+        }
+    }
+    // En PIXELS, comme la feuille : un corps en points grossirait avec le reglage d'echelle
+    // de Windows alors que tout le reste (marges, hauteurs) est en pixels.
+    police.setPixelSize(Jetons::Typo::base);
+    return police;
+}
+
+namespace
+{
+// La palette Qt (QPalette) colore ce que la feuille ne touche pas : le compteur QSpinBox,
+// les barres de defilement, les menus, les infobulles. Sans elle, en mode sombre, ces
+// elements resteraient clairs.
+QPalette palette_qt(const Palette &p)
+{
+    QPalette q;
+    q.setColor(QPalette::Window, QColor(p.fond_application));
+    q.setColor(QPalette::WindowText, QColor(p.texte_principal));
+    q.setColor(QPalette::Base, QColor(p.fond_surface));
+    q.setColor(QPalette::AlternateBase, QColor(p.fond_application));
+    q.setColor(QPalette::Text, QColor(p.texte_principal));
+    q.setColor(QPalette::Button, QColor(p.fond_surface));
+    q.setColor(QPalette::ButtonText, QColor(p.texte_principal));
+    q.setColor(QPalette::Highlight, QColor(p.accent));
+    q.setColor(QPalette::HighlightedText, QColor(p.texte_sur_fond_plein));
+    q.setColor(QPalette::ToolTipBase, QColor(p.fond_surface));
+    q.setColor(QPalette::ToolTipText, QColor(p.texte_principal));
+    q.setColor(QPalette::PlaceholderText, QColor(p.texte_secondaire));
+    q.setColor(QPalette::Disabled, QPalette::Text, QColor(p.texte_secondaire));
+    q.setColor(QPalette::Disabled, QPalette::WindowText, QColor(p.texte_secondaire));
+    q.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(p.texte_secondaire));
+    return q;
+}
+}
+
+void Theme::appliquer(Mode nouveau_mode)
+{
+    mode_courant() = nouveau_mode;
+    palette_courante() = (nouveau_mode == Mode::sombre) ? Palette::sombre() : Palette::claire();
+
+    auto *application = qobject_cast<QApplication *>(QCoreApplication::instance());
+    if (application == nullptr) {
+        return;
+    }
+
+    // Ordre : police, palette Qt, puis feuille. La feuille en dernier, parce que poser une
+    // feuille sur QApplication re-polit deja toutes les fenetres ouvertes.
+    QApplication::setFont(police_produit());
+    QApplication::setPalette(palette_qt(palette_courante()));
+    application->setStyleSheet(feuille_de_style());
+
+    emit notificateur()->theme_change();
+}
+
+Theme::Notificateur *Theme::notificateur()
+{
+    // Un seul notificateur pour toute l'application, detruit a la fin du programme.
+    static Notificateur instance;
+    return &instance;
+}
```

### 6.3 Lecture guidée du diff

| Bloc | Ce qu'il fait | Pourquoi |
|---|---|---|
| `mode_courant()`, `palette_courante()` | État du thème dans des **statiques de fonction** | Le script qualité refuse les variables globales (GLOB-02) ; la statique de fonction est initialisée au premier appel, sans problème d'ordre d'initialisation. |
| `Theme::fondApplication()` … | Lisent `palette().x` | Compatibilité totale avec l'existant. |
| `@texte-sur-fond-plein` | Nouveau jeton remplacé dans la feuille | Le blanc des boutons principaux devient sombre en mode sombre. |
| Bloc « VARIANTES » | Toutes les règles `[variante="…"]` | Une seule source de vérité ; `titrePage` et `sousTitrePage` ajoutées. |
| Règle commune `:disabled` | Fond `@bordure`, texte `@texte-secondaire` pour les trois boutons | Un bouton désactivé était auparavant identique à un bouton actif, en plus pâle : peu lisible. |
| `repolir()` | `unpolish`/`polish` du widget **et de ses enfants** | La règle `QFrame#messageAction[variante=…] QLabel` dépend de la propriété du **parent** : les enfants doivent être repolis aussi. |
| `appliquer_variante()` | Vide la feuille locale, pose la propriété, repolit | Vider la feuille locale efface les anciennes variantes posées par l'ancien code (fusion progressive). |
| `police_produit()` | Segoe UI → Noto Sans → DejaVu Sans, en **pixels** | Segoe UI existe sur toute machine Windows ; les deux autres servent sous Linux. Les pixels évitent l'écart pt/px entre 96 et 120 ppp. |
| `palette_qt()` | `QPalette` cohérente, y compris le groupe *Disabled* | Voir § 2.4. |
| `appliquer()` | L'ordre police → palette → feuille → signal | La feuille doit être posée **après** la police et la palette, sinon Qt repolit deux fois. |

### 6.4 Si tu as des couleurs en dur ailleurs (relevées à l'étape 0)

| Où | Remplacer par |
|---|---|
| Dans `theme.cpp` (une de tes règles) | Le jeton `@…` correspondant (`@accent`, `@bordure`, …) |
| Dans un `.cpp` avec `setStyleSheet("…#4f46e5…")` | Une variante : `Theme::appliquer_variante(w, "…")` et une règle dans la feuille |
| Dans un `QPainter` ou un `QChart` | `QColor(Theme::accent())` lu **au moment du dessin**, et une connexion à `theme_change()` qui redessine (modèle complet au § 6.5) |
| `page_budgets.cpp:257` (barre de progression) | Traité dans D-2 (§ 7.4 de D-2) |
| `dock.cpp` | Traité dans BO-4 (lot 2) |

### 6.5 Modèle pour un élément dessiné au code (ton tableau de bord, tes graphiques)

```cpp
// Dans le constructeur du widget qui dessine :
connect(Theme::notificateur(), &Theme::Notificateur::theme_change,
        this, &MonWidget::appliquer_theme);
appliquer_theme();                          // premier dessin avec le thème courant

void MonWidget::appliquer_theme()
{
    const Palette &p = Theme::palette();
    m_graphique->setBackgroundBrush(QColor(p.fond_surface));
    m_graphique->setTitleBrush(QColor(p.texte_principal));
    m_graphique->setTitleFont(QApplication::font());   // police du produit
    update();
}
```

**Pourquoi `this` en troisième argument** : si le widget est détruit, Qt coupe la connexion tout seul. Sans contexte, une lambda appelée après la destruction ferait planter l'application.

---

## 7. Étape 3 — Brancher dans `main.cpp` et `ui.pri` (5 min)

### 7.1 `src/main.cpp`

```diff
--- a/src/main.cpp
+++ b/src/main.cpp
@@ -12,6 +12,7 @@
 #include <QCoreApplication>
 #include <QDir>
 #include <QStandardPaths>
+#include <QStyleFactory>
 
 #include "core/contexte_application.h"
 #include "core/donnees/depot_budget.h"
@@ -58,9 +59,16 @@
     QCoreApplication::setOrganizationName(QStringLiteral("IFRI-G16"));
     QCoreApplication::setApplicationName(QStringLiteral("Cashflood"));
 
-    // Une seule feuille de style pour toute l'application (src/ui/theme.cpp) : aucune
-    // fenetre ne definit de couleur elle-meme.
-    application.setStyleSheet(Theme::feuille_de_style());
+    // Fusion (refonte D-0) : le meme dessin de base sous Windows 11 et sous Linux. Sans lui,
+    // les widgets que la feuille ne touche pas (QSpinBox, barres de defilement) prennent
+    // l'aspect natif de Windows, different de nos captures. Fusion est compile dans Qt
+    // lui-meme : rien a installer chez le professeur.
+    application.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
+
+    // Police, palette Qt et feuille de style en un seul appel (src/ui/theme.cpp) : aucune
+    // fenetre ne definit de couleur elle-meme. Le mode sombre (BO-4) relira ici le reglage
+    // enregistre ; pour l'instant, le produit demarre en clair.
+    Theme::appliquer(Theme::Mode::clair);
 
     // ------------------------------------------------------------------------
     // La composition (S2b). Trois etages, toujours dans cet ordre : la connexion,
```

**Pourquoi avant la fenêtre** : `setStyle` et `appliquer` doivent précéder la création des widgets, sinon la fenêtre est d'abord peinte avec le style natif puis repeinte (scintillement au démarrage).

### 7.2 `src/ui/ui.pri`

```diff
--- a/src/ui/ui.pri
+++ b/src/ui/ui.pri
@@ -5,6 +5,10 @@
 HEADERS += $$PWD/jetons.h
 HEADERS += $$PWD/icones.h
 SOURCES += $$PWD/icones.cpp
+# Icones Lucide en SVG (refonte D-1) : le module svg est ajoute ici, pas dans le .pro,
+# pour que tout projet qui inclut ui.pri le recoive.
+QT += svg
+RESOURCES += $$PWD/icones.qrc
 HEADERS += $$PWD/composants.h
 SOURCES += $$PWD/composants.cpp
 HEADERS += $$PWD/retours.h
@@ -15,6 +19,8 @@
 SOURCES += $$PWD/menu.cpp
 
 # --- Assemblage (M8) : la fenetre et le theme ---
+HEADERS += $$PWD/palette.h
+SOURCES += $$PWD/palette.cpp
 HEADERS += $$PWD/theme.h
 SOURCES += $$PWD/theme.cpp
 HEADERS += $$PWD/fenetre_principale.h
```

> Ce diff contient aussi les lignes `QT += svg` et `RESOURCES` de la fiche **D-1**. Si tu appliques D-0 **seul**, ne garde que l'ajout de `palette.h` et `palette.cpp`. Si tu appliques D-0 et D-1 ensemble (recommandé), garde tout.

**Pourquoi `palette` avant `theme`** : l'ordre n'a pas d'effet sur la compilation, mais il documente la dépendance (le thème lit la palette).

**Vérifier** : *Compiler* dans Qt Creator → 0 erreur, 0 avertissement. Lancer l'application : elle doit être **identique** à avant, sauf le dialogue « Supprimer le compte » dont le titre est désormais stylé.

---

## 8. Étape 4 — Les tests (20 min)

### 8.1 `tests/test_theme.cpp` (nouveau)

```cpp
// ----------------------------------------------------------------------------
// test_theme.cpp
// Role : verifie la refonte D-0 : contrastes des deux palettes, variantes portees par
//        une propriete, bascule clair/sombre, police d'application unique.
// Module : refonte du theme (fiche D-0)   Auteur : Stane   Date : 08/12/2026
// Remarque : projet SEPARE (tests_theme.pro) parce qu'il cree des widgets ; tests.pro
//            l'exclut explicitement, comme test_barre_filtres.cpp.
// ----------------------------------------------------------------------------
#include <QtTest>

#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QtMath>

#include "ui/jetons.h"
#include "ui/palette.h"
#include "ui/theme.h"

namespace
{
// Luminance relative WCAG 2.x d'une couleur #rrggbb.
double luminance(const QString &hexa)
{
    const QColor couleur(hexa);
    auto canal = [](double valeur) {
        return valeur <= 0.03928 ? valeur / 12.92 : qPow((valeur + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * canal(couleur.redF()) + 0.7152 * canal(couleur.greenF())
           + 0.0722 * canal(couleur.blueF());
}

// Rapport de contraste WCAG entre deux couleurs (de 1:1 a 21:1).
double contraste(const QString &premier, const QString &second)
{
    const double clair = qMax(luminance(premier), luminance(second));
    const double sombre = qMin(luminance(premier), luminance(second));
    return (clair + 0.05) / (sombre + 0.05);
}

// La couleur peinte au centre-haut d'un widget (son fond, pour un bouton).
QString couleur_peinte(QWidget *widget)
{
    QApplication::processEvents();
    const QImage image = widget->grab().toImage();
    return image.pixelColor(image.width() / 2, 3).name();
}
}

class TestTheme : public QObject
{
    Q_OBJECT

private:
    // Les couples qui portent du TEXTE (4,5:1) et les bordures d'interaction (3:1).
    void verifier_contrastes(const Palette &p)
    {
        const struct { QString texte; QString fond; double seuil; const char *nom; } couples[] = {
            { p.texte_principal, p.fond_application, 4.5, "texte principal / application" },
            { p.texte_principal, p.fond_surface, 4.5, "texte principal / surface" },
            { p.texte_principal, p.selection, 4.5, "texte principal / selection" },
            { p.texte_secondaire, p.fond_application, 4.5, "texte secondaire / application" },
            { p.texte_secondaire, p.fond_surface, 4.5, "texte secondaire / surface" },
            { p.texte_secondaire, p.accent_clair, 4.5, "texte secondaire / accent clair" },
            { p.positif, p.fond_surface, 4.5, "positif / surface" },
            { p.negatif, p.fond_surface, 4.5, "negatif / surface" },
            { p.avertissement, p.fond_surface, 4.5, "avertissement / surface" },
            { p.texte_sur_fond_plein, p.accent, 4.5, "texte plein / accent" },
            { p.texte_sur_fond_plein, p.accent_survol, 4.5, "texte plein / accent survol" },
            { p.texte_sur_fond_plein, p.negatif, 4.5, "texte plein / negatif" },
            { p.accent, p.accent_clair, 4.5, "accent / accent clair" },
            { p.bordure_interaction, p.fond_surface, 3.0, "bordure interaction / surface" },
            { p.bordure_interaction, p.fond_application, 3.0, "bordure interaction / application" },
        };
        for (const auto &couple : couples) {
            const double mesure = contraste(couple.texte, couple.fond);
            QVERIFY2(mesure >= couple.seuil,
                     qPrintable(QStringLiteral("%1 : %2:1 (seuil %3:1)")
                                    .arg(QLatin1String(couple.nom))
                                    .arg(mesure, 0, 'f', 2)
                                    .arg(couple.seuil)));
        }
    }

private slots:
    void cleanup()
    {
        // Chaque test repart du mode clair : l'ordre des tests ne doit rien changer.
        Theme::appliquer(Theme::Mode::clair);
    }

    void palette_claire_respecte_les_contrastes() { verifier_contrastes(Palette::claire()); }

    void palette_sombre_respecte_les_contrastes() { verifier_contrastes(Palette::sombre()); }

    void la_feuille_ne_garde_aucun_jeton_non_remplace()
    {
        // Un « @jeton » oublie dans la table rend la regle invalide SANS erreur visible.
        Theme::appliquer(Theme::Mode::clair);
        QVERIFY2(!Theme::feuille_de_style().contains(QLatin1Char('@')), "jeton clair restant");
        Theme::appliquer(Theme::Mode::sombre);
        QVERIFY2(!Theme::feuille_de_style().contains(QLatin1Char('@')), "jeton sombre restant");
    }

    void la_variante_est_une_propriete_sans_feuille_locale()
    {
        QPushButton bouton(QStringLiteral("Ajouter"));
        bouton.setStyleSheet(QStringLiteral("QPushButton { color: red; }"));
        Theme::appliquer_variante(&bouton, QStringLiteral("boutonPrincipal"));
        QCOMPARE(bouton.property("variante").toString(), QStringLiteral("boutonPrincipal"));
        QVERIFY(bouton.styleSheet().isEmpty());
    }

    void la_variante_peint_l_accent_meme_posee_apres_affichage()
    {
        QPushButton bouton(QStringLiteral("Ajouter"));
        bouton.resize(160, 40);
        bouton.show();
        QApplication::processEvents();
        Theme::appliquer_variante(&bouton, QStringLiteral("boutonPrincipal"));
        QCOMPARE(couleur_peinte(&bouton), Palette::claire().accent);
    }

    void la_bascule_repeint_les_variantes_existantes()
    {
        QPushButton bouton(QStringLiteral("Ajouter"));
        bouton.resize(160, 40);
        Theme::appliquer_variante(&bouton, QStringLiteral("boutonPrincipal"));
        bouton.show();
        QCOMPARE(couleur_peinte(&bouton), Palette::claire().accent);

        Theme::appliquer(Theme::Mode::sombre);
        QCOMPARE(couleur_peinte(&bouton), Palette::sombre().accent);
        QCOMPARE(Theme::accent(), Palette::sombre().accent);
    }

    void la_bascule_emet_le_signal()
    {
        QSignalSpy espion(Theme::notificateur(), &Theme::Notificateur::theme_change);
        Theme::appliquer(Theme::Mode::sombre);
        QCOMPARE(espion.count(), 1);
        QVERIFY(Theme::mode() == Theme::Mode::sombre);
    }

    void la_police_d_application_suit_le_produit()
    {
        // Avant D-0 : QApplication::font() restait la police du systeme, que recoivent
        // Qt Charts et tout QFont() du code. C'etait l'origine des polices « qui changent ».
        Theme::appliquer(Theme::Mode::clair);
        QCOMPARE(QApplication::font().pixelSize(), int(Jetons::Typo::base));
        QCOMPARE(QApplication::font().family(), Theme::police_produit().family());
        QLabel etiquette(QStringLiteral("texte"));
        QCOMPARE(etiquette.font().family(), Theme::police_produit().family());
    }
};

QTEST_MAIN(TestTheme)

#include "test_theme.moc"
```

### 8.2 `tests/tests_theme.pro` (nouveau)

```
# Projet de tests du THEME (refonte D-0), separe de tests.pro et de tests_ui.pro.
#
# Pourquoi un projet a part : il cree des widgets et lit les pixels peints, donc il a
# besoin de QtWidgets ; tests.pro doit rester sans fenetre (voir son en-tete).
# Usage : ouvrir dans Qt Creator, Executer qmake, Construire, Ctrl+R.
# Sans ecran (Linux) :  QT_QPA_PLATFORM=offscreen ./tests_theme

QT += core gui widgets testlib

CONFIG += c++11 console
CONFIG -= app_bundle

TARGET = tests_theme
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/../src $$PWD

HEADERS += $$PWD/../src/ui/jetons.h
HEADERS += $$PWD/../src/ui/palette.h
SOURCES += $$PWD/../src/ui/palette.cpp
HEADERS += $$PWD/../src/ui/theme.h
SOURCES += $$PWD/../src/ui/theme.cpp

SOURCES += $$PWD/test_theme.cpp
```

### 8.3 `tests/tests.pro` et `tests/tests_ui.pro`

```diff
--- a/tests/tests.pro
+++ b/tests/tests.pro
@@ -35,3 +35,5 @@
 # (mesure du 07/12/2026 : tests.pro ne compilait plus, alors qu'il annoncait 423 cas).
 # Ces tests-la vivent dans tests_ui.pro, qui demande widgets.
 SOURCES -= $$PWD/test_barre_filtres.cpp
+# Le theme cree des widgets : il a son propre projet (tests_theme.pro, refonte D-0).
+SOURCES -= $$PWD/test_theme.cpp
```

**Pourquoi** : `tests.pro` ramasse automatiquement tous les `test_*.cpp`. `test_theme.cpp` a son propre `main` (`QTEST_MAIN`) et a besoin d'une `QApplication` : il doit être **exclu** du projet sans fenêtre, sinon l'édition de liens échoue (deux `main`).

```diff
--- a/tests/tests_ui.pro
+++ b/tests/tests_ui.pro
@@ -13,7 +13,7 @@
 # Ce projet verifie DEF-FILTRES-01 : la barre de filtres doit relire ses listes quand les
 # donnees changent (R-10, R-11 et R-17 de la recette M8).
 
-QT += core widgets sql testlib
+QT += core widgets sql testlib svg
 QT -= gui
 
 CONFIG += c++11 console
@@ -36,5 +36,8 @@
 
 HEADERS += $$PWD/../src/ui/composants.h $$PWD/../src/ui/theme.h $$PWD/../src/ui/icones.h
 SOURCES += $$PWD/../src/ui/composants.cpp $$PWD/../src/ui/theme.cpp $$PWD/../src/ui/icones.cpp
+RESOURCES += $$PWD/../src/ui/icones.qrc
+HEADERS += $$PWD/../src/ui/palette.h
+SOURCES += $$PWD/../src/ui/palette.cpp
 
 SOURCES += $$PWD/test_barre_filtres.cpp
```

**Pourquoi** : les tests d'interface compilent `theme.cpp`, qui dépend maintenant de `palette.cpp` (et, avec D-1, des icônes SVG).

### 8.4 Ce que couvrent les 8 tests

| Test | Ce qu'il garantit | Ce qu'il attrape |
|---|---|---|
| `palette_claire_respecte_les_contrastes` / `palette_sombre_…` | 15 couples texte/fond ≥ 4,5:1 et bordure interactive ≥ 3:1, calculés selon la formule WCAG 2.1 | Une couleur modifiée à la main qui casse l'accessibilité |
| `la_feuille_ne_garde_aucun_jeton_non_remplace` (clair et sombre) | Aucun `@xxx` oublié dans la feuille | Un jeton ajouté dans la feuille mais pas dans `substituer_jetons` |
| `la_variante_est_une_propriete_sans_feuille_locale` | Plus de feuille locale | Un retour à l'ancien mécanisme |
| `la_variante_peint_l_accent_meme_posee_apres_affichage` | La couleur réellement peinte (capture de pixels) | L'oubli de `repolir()` (**test de mutation vérifié**) |
| `la_bascule_repeint_les_variantes_existantes` | Un bouton déjà affiché change de couleur | Une variante redevenue locale |
| `la_bascule_emet_le_signal` | `theme_change()` émis une fois | Les icônes et graphiques qui ne se redessineraient pas |
| `la_police_d_application_suit_le_produit` | `QApplication::font()` = police du produit | L'oubli de `setFont` (**test de mutation vérifié**) |
| `cleanup()` (pas un test) | Remet le mode clair après chaque test | Des tests qui dépendraient de leur ordre |

**Vérifier** : ouvrir `tests/tests_theme.pro` dans Qt Creator, *Exécuter* → `Totals: 10 passed, 0 failed` (8 tests plus `initTestCase` et `cleanupTestCase`, que QtTest compte aussi). Puis `tests.pro` → **423/0** et `tests_ui.pro` → **16/0** (ou plus si tu as ajouté des tests depuis : jamais moins).

### 8.5 Avertissement attendu du contrôle qualité

`python outils/controle_qualite.py --resume` signale **TEST-03** sur `test_theme.cpp`. C'est la même nature d'erreur que celle qui existe déjà sur `test_barre_filtres.cpp` : la règle attend que tout test soit enregistré dans `registre_tests.h`, alors que les tests à fenêtre ont leur propre `main`. C'est une règle **de niveau fichier** qu'un commentaire `qualite:ignore` ne peut pas lever. **À expliquer dans le rapport**, ou à corriger dans le script (exclure les fichiers qui contiennent `QTEST_MAIN`).

Bilan mesuré : 4 ERREUR / 392 AVERT après la fiche, contre 3 / 428 avant (une erreur TEST-03 de plus, 36 avertissements de moins).

---

## 9. Étape 5 — Outil de captures (facultatif, 2 min)

```diff
--- a/docs/design/outils/captures_ecrans.cpp
+++ b/docs/design/outils/captures_ecrans.cpp
@@ -11,6 +11,7 @@
 //            il clique, il mesure, il imprime.
 // ----------------------------------------------------------------------------
 #include <QApplication>
+#include <QStyleFactory>
 #include <QDir>
 #include <QElapsedTimer>
 #include <QFile>
@@ -173,7 +174,11 @@
     QApplication application(argc, argv);
     QCoreApplication::setOrganizationName(QStringLiteral("IFRI-G16"));
     QCoreApplication::setApplicationName(QStringLiteral("Cashflood-mesure"));
-    application.setStyleSheet(Theme::feuille_de_style());
+    // Refonte D-0 : meme demarrage que main.cpp. Le mode se choisit par la variable
+    // CAPTURE_THEME=sombre (outil de documentation seulement, pas le produit).
+    application.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
+    Theme::appliquer(qgetenv("CAPTURE_THEME") == "sombre" ? Theme::Mode::sombre
+                                                           : Theme::Mode::clair);
 
     const QString dossier = (argc > 1) ? QString::fromLocal8Bit(argv[1])
                                        : QStringLiteral("/tmp/captures_s8a");
```

`CAPTURE_THEME=sombre ./captures_ecrans` produit les captures en mode sombre. Utile pour le rapport et pour la recette de BO-4.

---

## 10. Vérification finale (critères de sortie)

| # | Critère | Comment le vérifier | Résultat ici (Qt 5.15, Linux) |
|---|---|---|---|
| 1 | Compilation sans avertissement des 4 projets | Onglet *Problèmes* vide | ✅ |
| 2 | `tests` | 423 réussis, 0 échec | ✅ |
| 3 | `tests_ui` | 16 réussis, 0 échec | ✅ |
| 4 | `tests_theme` | 10 PASS (8 tests + init/cleanup), 0 échec | ✅ |
| 5 | Mode clair identique | Comparer Comptes, Transactions, Budgets, Catégories, Réglages à `captures/` | ✅ (sauf titre du dialogue, voulu) |
| 6 | Police unique | Graphiques et tableau de bord dans la même famille que les menus | ✅ sur prototype ; **à vérifier sur ton tableau de bord** |
| 7 | Aucune couleur hors `palette.cpp` | `grep -rn "#[0-9a-fA-F]\{6\}" src --include=*.cpp \| grep -v palette.cpp` | Reste `dock.cpp` (BO-4) et `page_budgets.cpp` (D-2) |
| 8 | Windows 11, MinGW, Qt 5.12.12 | Recette du 11/12 | ⏳ *non testé ici* |

Capture de contrôle : `captures/D0_comptes_clair_sombre.png` et `captures/D0_transactions_clair_sombre.png` (à gauche le mode clair, identique à l'avant ; à droite le mode sombre forcé par l'outil de captures).

---

## 11. Pièges

| Piège | Symptôme | Parade |
|---|---|---|
| Oublier `repolir()` après un `setProperty` fait à la main | La variante ne s'affiche qu'après un survol | Toujours passer par `Theme::appliquer_variante()` |
| Réintroduire un `setStyleSheet` local avec une couleur | Le widget ne change plus de thème | Revue de code : `grep setStyleSheet src/` |
| `Q_OBJECT` sans relancer qmake | `undefined reference to vtable for Theme::Notificateur` | *Compiler → Exécuter qmake*, puis recompiler |
| `QFont("Segoe UI", 10)` dans un nouveau code | Taille en points, différente du reste | Partir de `QApplication::font()` et modifier `setPixelSize` / `setWeight` |
| `QColor` gardée en membre au lieu d'être relue | Couleur figée au thème de la construction | Relire `Theme::palette()` dans `appliquer_theme()` |
| Activer `AA_EnableHighDpiScaling` | Interface ×2 à 150 % | Voir § 2.5 |

---

## 12. Commit

```bash
git add src/ui/palette.h src/ui/palette.cpp src/ui/theme.h src/ui/theme.cpp src/main.cpp \
        src/ui/ui.pri tests/test_theme.cpp tests/tests_theme.pro tests/tests.pro tests/tests_ui.pro
git commit -m "D-0 : palettes claire/sombre, variantes par propriete, police unique, style Fusion"
```

Le correctif complet du lot (D-0 + D-1 + D-2) est aussi fourni : `code/refonte_D0_D2.patch`. Il s'applique sur le zip du 07/12 avec `git apply --3way code/refonte_D0_D2.patch` (vérifié ici : application propre et résultat identique). Sur ton dépôt actuel, `--3way` te montrera les conflits éventuels avec tes changements récents.
