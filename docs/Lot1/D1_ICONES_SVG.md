# Fiche D-1 — Icônes vectorielles Lucide

> **Lot 1, fichier 3 sur 4** · Ca$hfl00d, groupe 16 · version 1.0 du 08/12/2026
> **Auteur des fichiers touchés** : Stane · **Durée estimée** : 45 min
> **Prérequis** : **D-0 appliquée** (le rafraîchissement des icônes écoute `Theme::notificateur()`).

---

## 0. Rappel des directives

| Règle | Application dans cette fiche |
|---|---|
| R1 Zéro régression | L'interface publique de `icones.h` est **conservée** : `pixmap()` et `deux_etats()` gardent leur signature, l'énumération n'est étendue qu'**à la fin**. Aucun appelant (`menu.cpp`, `barre_navigation.cpp`, `retours.cpp`, `composants.cpp`) n'a besoin d'être modifié pour compiler. |
| R2 Qt 5.12.12 | Module **Qt SVG** (présent chez le professeur, confirmé). `QSvgRenderer` existe depuis Qt 4. |
| R3 `.ui` | Aucun `.ui` modifié. |
| R4 Couleurs | Les icônes n'ont **aucune** couleur propre : c'est l'appelant qui la donne, en la lisant dans le thème. |
| R6 Honnêteté | Code injecté depuis les fichiers compilés. *Non testé ici* : rendu sous Windows 11 avec MinGW. |
| Licences | Lucide est sous licence **ISC** (permissive, compatible avec un travail universitaire) ; le fichier de licence est livré avec les icônes et cité dans le rapport. |

Renvois : **Dossier 02**, module `src/ui/` ; **Dossier 03**, nommage (les valeurs de l'énumération restent en `PascalCase`, comme les valeurs existantes) ; fiche **U-3** (icônes dessinées au `QPainter`, que celle-ci remplace).

---

## 1. Objectif

| Avant (U-3) | Après (D-1) |
|---|---|
| 15 icônes tracées à la main au `QPainter` (lignes, arcs) | **34 icônes** dessinées par des professionnels, cohérentes (même grille de 24 px, même trait) |
| Tracés approximatifs (corbeille, crayon) | Tracés nets, reconnaissables |
| Ajouter une icône = écrire 20 lignes de géométrie | Ajouter une icône = copier un fichier `.svg` et ajouter une ligne |
| **Aucune** image pour l'état désactivé : Qt grise l'icône blanche, qui **disparaît** sur fond clair (bouton Supprimer de Transactions) | Image dédiée à l'état désactivé, lisible |
| Icônes figées à la couleur de la construction | Redessinées quand le thème change (BO-4) |

Les **19 icônes ajoutées** couvrent déjà les bonus des lots suivants : tableau de bord, calendrier (N-3), épargne et objectif (N-8), commande (N-2), rapport (N-7), import et export (BO-2), soleil et lune (BO-4), récurrence (BO-5), alerte (N-6), conseil (N-4), magie (N-5), annuler, fermer, graphique (BO-1), historique (BO-7), filtres (D-2). **Aucun bonus n'aura à toucher au module d'icônes.**

---

## 2. Comprendre avant de coder

### 2.1 Comment on recolore une icône SVG

Un fichier Lucide ressemble à ceci :

```xml
<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24"
     fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"
     stroke-linejoin="round">
  <path d="M3 6h18" /><path d="M19 6v14c0 1-1 2-2 2H7c-1 0-2-1-2-2V6" /> ...
</svg>
```

`currentColor` est un mot du web qui signifie « la couleur du texte ». `QSvgRenderer` ne le comprend pas : on **remplace le texte** `currentColor` par `#4f46e5` (par exemple) avant le rendu. C'est simple, sûr et rapide (le texte SVG est gardé en cache).

### 2.2 Pourquoi un trait de 1,75 au lieu de 2

À 16 px (taille des boutons), un trait de 2 unités sur une grille de 24 donne 1,33 px : l'icône paraît **plus grasse** que le texte Segoe UI à côté. À 1,75, le poids visuel s'aligne sur le texte. C'est le réglage recommandé par Lucide pour les petites tailles.

### 2.3 Pourquoi un rapport de 2

On dessine l'image à **deux fois** la taille demandée et on déclare `setDevicePixelRatio(2.0)`. Qt l'affiche à la bonne taille, mais un écran à 150 % ou 200 % trouve assez de pixels : l'icône reste nette, sans fichier supplémentaire.

### 2.4 Pourquoi l'état désactivé était invisible

Quand une `QIcon` n'a pas d'image pour `QIcon::Disabled`, le style la **calcule** en grisant l'image normale. Une icône **blanche** (bouton Danger) grisée devient gris très clair sur un fond désactivé gris clair : contraste quasi nul. `icone_bouton()` fournit une image explicite dans la couleur `texte_secondaire`, la même que le libellé désactivé (règle `:disabled` de D-0).

---

## 3. Architecture minimale

```
src/ui/
├── icones.h          (étendu)   énumération + pixmap() + deux_etats() + icone_bouton() (nouveau)
├── icones.cpp        (réécrit)  correspondance Nom → fichier, cache, recoloration, rendu
├── icones.qrc        (NOUVEAU)  liste des 34 SVG compilés dans l'exécutable
├── icones/           (NOUVEAU)  34 fichiers .svg + LICENCE_LUCIDE.txt
├── composants.cpp    (modifié)  habiller_bouton : état désactivé + redessin au changement de thème
└── ui.pri            (+2 lignes) QT += svg, RESOURCES += icones.qrc

tests/tests_ui.pro    (modifié)  QT += svg, RESOURCES (les tests à fenêtre affichent des icônes)
```

Chemin d'une icône à l'écran :

```
habiller_bouton(bouton, Variante::Danger, Icones::Nom::Supprimer)
  └─ dessiner_icone()  ← appelée tout de suite, puis à chaque theme_change()
       └─ Icones::icone_bouton(Supprimer, 16, texte_sur_fond_plein, texte_secondaire)
            └─ pixmap() ×3 (Normal, Active, Disabled)
                 └─ source_svg(Supprimer) : ":/icones/trash-2.svg" (cache, trait 1,75)
                      └─ "currentColor" → "#ffffff" → QSvgRenderer → QPixmap 32×32 @2x
```

---

## 4. Étape 1 — Copier les icônes et le fichier de ressources (10 min)

**Quoi** : le dossier `src/ui/icones/` (34 `.svg` et `LICENCE_LUCIDE.txt`) et `src/ui/icones.qrc`.

**Comment** : copie le dossier `code/src/ui/icones/` et le fichier `code/src/ui/icones.qrc` du zip du lot dans ton dépôt, aux mêmes emplacements.

Les SVG viennent du paquet officiel `lucide-static` version **1.88.0** (`npm pack lucide-static@1.88.0`, dossier `icons/`). La seule retouche est le retrait du commentaire `<!-- @license … -->` de chaque fichier (la licence est dans `LICENCE_LUCIDE.txt`, ce qui est la forme exigée par ISC).

### 4.1 `src/ui/icones.qrc`

```xml
<!DOCTYPE RCC><RCC version="1.0">
<!-- Icones Lucide (licence ISC, voir icones/LICENCE_LUCIDE.txt). Ajouter une icone = une ligne ici + une ligne dans icones.cpp. -->
<qresource prefix="/">
    <file>icones/arrow-up-down.svg</file>
    <file>icones/bell.svg</file>
    <file>icones/calendar-days.svg</file>
    <file>icones/chart-pie.svg</file>
    <file>icones/chevron-down.svg</file>
    <file>icones/chevron-up.svg</file>
    <file>icones/circle-check.svg</file>
    <file>icones/circle-x.svg</file>
    <file>icones/command.svg</file>
    <file>icones/credit-card.svg</file>
    <file>icones/download.svg</file>
    <file>icones/file-text.svg</file>
    <file>icones/flag.svg</file>
    <file>icones/history.svg</file>
    <file>icones/layout-dashboard.svg</file>
    <file>icones/list-filter.svg</file>
    <file>icones/lightbulb.svg</file>
    <file>icones/moon.svg</file>
    <file>icones/package-open.svg</file>
    <file>icones/pencil.svg</file>
    <file>icones/piggy-bank.svg</file>
    <file>icones/plus.svg</file>
    <file>icones/repeat.svg</file>
    <file>icones/search.svg</file>
    <file>icones/settings.svg</file>
    <file>icones/sparkles.svg</file>
    <file>icones/sun.svg</file>
    <file>icones/tag.svg</file>
    <file>icones/target.svg</file>
    <file>icones/trash-2.svg</file>
    <file>icones/triangle-alert.svg</file>
    <file>icones/undo-2.svg</file>
    <file>icones/upload.svg</file>
    <file>icones/x.svg</file>
</qresource>
</RCC>
```

**Pourquoi un `.qrc`** : les fichiers sont **compilés dans l'exécutable** par `rcc`. Rien à copier à côté du `.exe`, aucun chemin à gérer, ça marche chez le professeur sans installation.

**Vérifier** : dans Qt Creator, le nœud *Resources → icones.qrc* apparaît sous le projet après l'étape 3.

---

## 5. Étape 2 — Le module d'icônes (20 min)

### 5.1 `src/ui/icones.h`

```diff
--- a/src/ui/icones.h
+++ b/src/ui/icones.h
@@ -1,11 +1,12 @@
 // ----------------------------------------------------------------------------
 // icones.h
-// Role : les pictogrammes de l'application, dessines au trait (lot U-3).
+// Role : les pictogrammes de l'application (lot U-3).
 // Module : M8-U, lot U-3   Auteur : Stane   Date : 03/12/2026
-// Remarque : aucune image externe, aucun fichier .qrc, aucune dependance QtSvg.
-//            Chaque icone est un trace QPainter dans une grille de 24 x 24,
-//            mis a l'echelle demandee. Meme famille, meme epaisseur de trait :
-//            c'est ce qui rend l'ensemble homogene (critere de sortie 9).
+//          Refonte D-1 le 08/12/2026 : les traces QPainter sont remplaces par les
+//          icones Lucide (SVG, licence ISC) rangees dans icones.qrc. L'interface de
+//          ce fichier ne change pas : aucun appelant n'est a modifier.
+// Remarque : meme famille, meme epaisseur de trait : c'est ce qui rend l'ensemble
+//            homogene (critere de sortie 9).
 //            La couleur est TOUJOURS passee par l'appelant, qui la prend dans
 //            Theme : aucune couleur n'est ecrite ici (critere de sortie 1).
 // ----------------------------------------------------------------------------
@@ -35,7 +36,27 @@
     Succes,         // cercle coche
     Attention,      // triangle
     Erreur,         // cercle croix
-    Vide            // boite ouverte : etat vide
+    Vide,           // boite ouverte : etat vide
+    // --- Ajoutees par D-1 pour les bonus (a la FIN : les valeurs existantes ne bougent pas)
+    TableauDeBord,  // BO-8
+    Calendrier,     // N-3 calendrier des depenses, BO-5 echeances
+    Epargne,        // N-8 objectifs d'epargne
+    Commande,       // N-2 palette de commandes
+    Rapport,        // N-7 rapport mensuel PDF
+    Importer,       // BO-2
+    Exporter,       // BO-2
+    ThemeClair,     // BO-4
+    ThemeSombre,    // BO-4
+    Objectif,       // N-8
+    Recurrence,     // BO-5
+    Alerte,         // N-6 alertes de budget
+    Conseil,        // N-4 analyses et conseils
+    Magie,          // N-5 saisie rapide
+    Annuler,        // N-6 toast « Annuler »
+    Fermer,         // fermeture d'un toast ou d'un panneau
+    Graphique,      // BO-1
+    Historique,     // BO-7 restauration
+    Filtres         // D-2 : bouton qui replie les filtres des transactions
 };
 
 // Une icone d'une seule couleur, a la taille demandee (16 ou 20 px).
@@ -44,6 +65,11 @@
 // Une icone qui change de couleur quand le bouton est coche (navigation) :
 // couleur « au repos » pour l'etat normal, « active » pour l'etat selectionne.
 QIcon deux_etats(Nom nom, int taille, const QColor &au_repos, const QColor &actif);
+
+// L'icone d'un bouton d'action : une couleur normale ET une couleur pour l'etat desactive.
+// Sans la seconde, Qt grise lui-meme l'image normale ; une icone blanche devient alors
+// invisible sur le fond clair d'un bouton desactive (defaut de la corbeille, D-1).
+QIcon icone_bouton(Nom nom, int taille, const QColor &normale, const QColor &desactivee);
 }
 
 #endif // ICONES_H
```

**Pourquoi les nouvelles valeurs à la fin** : si un code quelque part convertit le nom en entier (le cache le fait), insérer au milieu décalerait toutes les valeurs suivantes. Ajouter à la fin est sans risque.

### 5.2 `src/ui/icones.cpp` (remplacement complet)

```cpp
// ----------------------------------------------------------------------------
// icones.cpp
// Role : implementation de icones.h : chaque icone est un fichier SVG Lucide
//        (ressource :/icones/...), recolore puis rendu a la taille demandee.
// Module : M8-U, lot U-3   Auteur : Stane   Date : 03/12/2026
//          Refonte D-1 le 08/12/2026 : SVG Lucide (licence ISC) a la place des
//          traces QPainter ; ajout de icone_bouton() (etat desactive).
// ----------------------------------------------------------------------------
#include "icones.h"

#include <QFile>
#include <QHash>
#include <QPainter>
#include <QSvgRenderer>

namespace
{
// Epaisseur du trait. Lucide dessine a 2 unites sur 24 ; a 16 px, ce trait parait lourd
// a cote d'un texte de 14 px. 1,75 garde la famille Lucide en l'allegeant d'un cran.
const char *const EPAISSEUR_TRAIT = "1.75";

// Le fichier de chaque icone, dans icones.qrc. Une icone absente de cette table
// (Aucune) donne une image transparente, jamais un plantage.
QString fichier(Icones::Nom nom)
{
    switch (nom) {
    case Icones::Nom::Comptes:       return QStringLiteral("credit-card");
    case Icones::Nom::Transactions:  return QStringLiteral("arrow-up-down");
    case Icones::Nom::Budgets:       return QStringLiteral("target");
    case Icones::Nom::Categories:    return QStringLiteral("tag");
    case Icones::Nom::Reglages:      return QStringLiteral("settings");
    case Icones::Nom::Ajouter:       return QStringLiteral("plus");
    case Icones::Nom::Modifier:      return QStringLiteral("pencil");
    case Icones::Nom::Supprimer:     return QStringLiteral("trash-2");
    case Icones::Nom::Monter:        return QStringLiteral("chevron-up");
    case Icones::Nom::Descendre:     return QStringLiteral("chevron-down");
    case Icones::Nom::Rechercher:    return QStringLiteral("search");
    case Icones::Nom::Succes:        return QStringLiteral("circle-check");
    case Icones::Nom::Attention:     return QStringLiteral("triangle-alert");
    case Icones::Nom::Erreur:        return QStringLiteral("circle-x");
    case Icones::Nom::Vide:          return QStringLiteral("package-open");
    case Icones::Nom::TableauDeBord: return QStringLiteral("layout-dashboard");
    case Icones::Nom::Calendrier:    return QStringLiteral("calendar-days");
    case Icones::Nom::Epargne:       return QStringLiteral("piggy-bank");
    case Icones::Nom::Commande:      return QStringLiteral("command");
    case Icones::Nom::Rapport:       return QStringLiteral("file-text");
    case Icones::Nom::Importer:      return QStringLiteral("upload");
    case Icones::Nom::Exporter:      return QStringLiteral("download");
    case Icones::Nom::ThemeClair:    return QStringLiteral("sun");
    case Icones::Nom::ThemeSombre:   return QStringLiteral("moon");
    case Icones::Nom::Objectif:      return QStringLiteral("flag");
    case Icones::Nom::Recurrence:    return QStringLiteral("repeat");
    case Icones::Nom::Alerte:        return QStringLiteral("bell");
    case Icones::Nom::Conseil:       return QStringLiteral("lightbulb");
    case Icones::Nom::Magie:         return QStringLiteral("sparkles");
    case Icones::Nom::Annuler:       return QStringLiteral("undo-2");
    case Icones::Nom::Fermer:        return QStringLiteral("x");
    case Icones::Nom::Graphique:     return QStringLiteral("chart-pie");
    case Icones::Nom::Historique:    return QStringLiteral("history");
    case Icones::Nom::Filtres:       return QStringLiteral("list-filter");
    case Icones::Nom::Aucune:        break;
    }
    return QString();
}

// Le texte SVG d'une icone, lu une seule fois puis garde en memoire : une page qui
// affiche 50 lignes ne relit pas 50 fois le meme fichier.
QByteArray source_svg(Icones::Nom nom)
{
    static QHash<int, QByteArray> cache;
    const int cle = int(nom);
    if (!cache.contains(cle)) {
        QByteArray contenu;
        const QString nom_fichier = fichier(nom);
        if (!nom_fichier.isEmpty()) {
            QFile ressource(QStringLiteral(":/icones/%1.svg").arg(nom_fichier));
            if (ressource.open(QIODevice::ReadOnly)) {
                contenu = ressource.readAll();
                contenu.replace("stroke-width=\"2\"",
                                QByteArray("stroke-width=\"") + EPAISSEUR_TRAIT + '"');
            }
        }
        cache.insert(cle, contenu);
    }
    return cache.value(cle);
}
}

QPixmap Icones::pixmap(Nom nom, int taille, const QColor &couleur)
{
    // Deux fois la resolution demandee : l'icone reste nette sur un ecran a densite
    // elevee, sans fichier supplementaire.
    const qreal rapport = 2.0;
    QPixmap image(int(taille * rapport), int(taille * rapport));
    image.setDevicePixelRatio(rapport);
    image.fill(Qt::transparent);

    QByteArray svg = source_svg(nom);
    if (svg.isEmpty()) {
        return image;
    }

    // Lucide dessine avec stroke="currentColor" : on remplace ce mot par la couleur voulue.
    // La couleur vient TOUJOURS de l'appelant, qui la prend dans Theme (critere 1).
    svg.replace("currentColor", couleur.name().toLatin1());

    QSvgRenderer rendu(svg);
    QPainter peintre(&image);
    peintre.setRenderHint(QPainter::Antialiasing, true);
    rendu.render(&peintre, QRectF(0, 0, taille, taille));
    peintre.end();
    return image;
}

QIcon Icones::deux_etats(Nom nom, int taille, const QColor &au_repos, const QColor &actif)
{
    QIcon icone;
    icone.addPixmap(pixmap(nom, taille, au_repos), QIcon::Normal, QIcon::Off);
    icone.addPixmap(pixmap(nom, taille, actif), QIcon::Normal, QIcon::On);
    icone.addPixmap(pixmap(nom, taille, actif), QIcon::Active, QIcon::Off);
    return icone;
}

QIcon Icones::icone_bouton(Nom nom, int taille, const QColor &normale, const QColor &desactivee)
{
    QIcon icone;
    icone.addPixmap(pixmap(nom, taille, normale), QIcon::Normal, QIcon::Off);
    icone.addPixmap(pixmap(nom, taille, normale), QIcon::Active, QIcon::Off);
    icone.addPixmap(pixmap(nom, taille, desactivee), QIcon::Disabled, QIcon::Off);
    return icone;
}
```

**Lecture guidée** :

| Fonction | Rôle | Détail important |
|---|---|---|
| `fichier(Nom)` | Nom → nom du fichier Lucide | Un `switch` **sans `default`** : si quelqu'un ajoute une valeur à l'énumération sans l'ajouter ici, le compilateur avertit (`-Wswitch`). Avec R1 (« 0 avertissement »), l'oubli est impossible. |
| `source_svg(Nom)` | Lit le fichier une fois, règle le trait, garde en cache | Le cache est une statique de fonction (pas de globale, règle GLOB-02). |
| `pixmap(Nom, taille, couleur)` | Rendu d'une image recolorée | Signature **inchangée** : les appelants existants profitent des nouvelles icônes sans modification. |
| `deux_etats(…)` | Icône repos / actif (barre de navigation) | Inchangée. |
| `icone_bouton(…)` | **Nouvelle** : Normal + Active + **Disabled** | Corrige la corbeille invisible. |

---

## 6. Étape 3 — Brancher dans les boutons, le projet et les tests (10 min)

### 6.1 `src/ui/composants.cpp` (fonction `habiller_bouton`)

```diff
--- a/src/ui/composants.cpp
+++ b/src/ui/composants.cpp
@@ -45,13 +45,23 @@
     bouton->setMinimumHeight(Jetons::Espace::xxl + Jetons::Espace::xs);   // 36 px
 
     if (icone != Icones::Nom::Aucune) {
-        // La couleur de l'icone suit la variante : blanche sur un fond plein,
-        // celle du texte sur un fond clair.
-        const QColor couleur = (variante == Variante::Secondaire)
-                                   ? QColor(Theme::textePrincipal())
-                                   : QColor(Theme::texteSurFondPlein());
-        bouton->setIcon(Icones::deux_etats(icone, Jetons::Icone::petite, couleur, couleur));
+        // L'icone suit la variante : couleur « pleine » sur un fond plein, couleur du texte
+        // sur un fond clair ; et, depuis D-1, une couleur pour l'etat DESACTIVE (sinon Qt
+        // grise lui-meme l'icone blanche, qui disparait sur le fond clair du bouton).
+        auto dessiner_icone = [bouton, variante, icone]() {
+            const QColor normale = (variante == Variante::Secondaire)
+                                       ? QColor(Theme::textePrincipal())
+                                       : QColor(Theme::texteSurFondPlein());
+            bouton->setIcon(Icones::icone_bouton(icone, Jetons::Icone::petite, normale,
+                                                 QColor(Theme::texteSecondaire())));
+        };
+        dessiner_icone();
         bouton->setIconSize(QSize(Jetons::Icone::petite, Jetons::Icone::petite));
+
+        // Au changement de theme (BO-4), l'image est redessinee avec la nouvelle palette.
+        // Le bouton sert de « contexte » a la connexion : detruit, il se deconnecte seul.
+        QObject::connect(Theme::notificateur(), &Theme::Notificateur::theme_change, bouton,
+                         dessiner_icone);
     }
 }
 
```

**Pourquoi une lambda connectée avec `bouton` comme contexte** :
- la même fonction dessine l'icône **au départ** et **après chaque changement de thème** : un seul endroit à maintenir ;
- passer `bouton` en troisième argument de `connect` attache la connexion à la vie du bouton : quand le bouton est détruit (fermeture d'un dialogue), Qt coupe la connexion. Sans cela, le prochain changement de thème appellerait une lambda sur un bouton détruit, donc un **plantage**.

**Pourquoi ces couleurs** : sur un bouton Principal ou Danger (fond plein), l'icône prend `texte_sur_fond_plein` comme le libellé ; sur un bouton Secondaire (fond clair), `texte_principal`. À l'état désactivé, toutes prennent `texte_secondaire`, comme le libellé désactivé de D-0.

### 6.2 `src/ui/ui.pri`

Les deux lignes `QT += svg` et `RESOURCES += $$PWD/icones.qrc` (diff complet dans D-0, § 7.2).

**Pourquoi `QT += svg` dans `ui.pri` et pas dans `Cashflood.pro`** : le module qui en a besoin le déclare lui-même. Si un jour `ui.pri` est inclus ailleurs (outil de captures, tests), la dépendance suit.

### 6.3 `tests/tests_ui.pro`

Les lignes `svg` et `RESOURCES` (diff complet dans D-0, § 8.3). Sans elles, les tests à fenêtre compilent mais les icônes sont **vides** (le `.qrc` n'est pas embarqué) et l'édition de liens échoue sur `QSvgRenderer`.

### 6.4 Vérifier

1. *Exécuter qmake*, puis *Compiler* : 0 erreur, 0 avertissement.
2. Lancer l'application :
   - la barre latérale montre les nouvelles icônes (carte, flèches, cible, étiquette, engrenage) ;
   - page **Transactions** sans sélection : la **corbeille du bouton Supprimer désactivé est visible** (grise) ;
   - page **Réglages** : l'icône du bouton Enregistrer est visible.
3. `tests_ui` → 16/0 ; `tests` → 423/0 ; `tests_theme` → 10 PASS/0.

Capture de contrôle : `captures/D1_reglages_avant_apres.png`.

---

## 7. Procédure : ajouter une icône (pour tous les bonus)

1. Chercher l'icône sur le site de Lucide (lucide.dev, rubrique *Icons*) ; noter son **nom de fichier** (ex. `wallet`).
2. Copier `icons/wallet.svg` depuis le paquet `lucide-static` dans `src/ui/icones/` et retirer la ligne `<!-- @license … -->`.
3. Ajouter `<file>icones/wallet.svg</file>` dans `icones.qrc`.
4. Ajouter `Portefeuille` **à la fin** de `enum class Nom` dans `icones.h`, après `Filtres` (penser à la virgule après `Filtres`).
5. Ajouter `case Icones::Nom::Portefeuille: return QStringLiteral("wallet");` dans `fichier()`.
6. Compiler : si l'étape 5 a été oubliée, l'avertissement `-Wswitch` le signale.

Utilisation :

```cpp
// Bouton : laisser habiller_bouton choisir les couleurs (thème, état désactivé)
Composants::habiller_bouton(bouton, Composants::Variante::Secondaire, Icones::Nom::Portefeuille);

// Image seule (un QLabel, une cellule) : lire la couleur DANS le thème au moment du dessin
etiquette->setPixmap(Icones::pixmap(Icones::Nom::Portefeuille, 20, QColor(Theme::accent())));
// … et redessiner sur Theme::notificateur()->theme_change (modèle dans D-0, § 6.5)
```

`habiller_bouton(QPushButton*, Variante, Icones::Nom = Icones::Nom::Aucune)` est déclarée dans `composants.h` ; `Variante` vaut `Principal`, `Secondaire` ou `Danger`.

---

## 8. Critères de sortie

| # | Critère | Résultat ici (Qt 5.15, Linux) |
|---|---|---|
| 1 | Compilation sans avertissement | ✅ |
| 2 | Les trois suites de tests vertes | ✅ 423/0, 16/0, 10 PASS/0 |
| 3 | Corbeille désactivée visible | ✅ (capture) |
| 4 | Icônes redessinées au changement de thème | ✅ en sombre via l'outil de captures |
| 5 | `LICENCE_LUCIDE.txt` présent et cité dans le rapport | ✅ présent ; citation : lot 6 |
| 6 | Rendu net à 125 % et 150 % sous Windows 11 | ⏳ *non testé ici* |

---

## 9. Pièges

| Piège | Symptôme | Parade |
|---|---|---|
| Oublier *Exécuter qmake* après l'ajout du `.qrc` | Icônes vides, aucun message | Toujours relancer qmake après une modification d'un `.pri` ou d'un `.qrc` |
| Fichier ajouté au dossier mais pas au `.qrc` | Icône vide | Étape 3 de la procédure |
| `QIcon(":/icones/x.svg")` utilisé directement | Icône noire (`currentColor` non remplacé), fixe | Toujours passer par `Icones::pixmap` |
| Couleur écrite en dur (`QColor("#fff")`) | L'icône ne suit pas le thème | La lire dans `Theme::palette()` |
| `connect` d'une lambda **sans** objet contexte | Plantage après fermeture d'un dialogue puis changement de thème | Toujours passer le widget en 3ᵉ argument |
| Qt SVG absent | `Project ERROR: Unknown module(s) in QT: svg` | Cocher *Qt SVG* dans la maintenance de Qt (document du lot 6) |

---

## 10. Commit

```bash
git add src/ui/icones.h src/ui/icones.cpp src/ui/icones.qrc src/ui/icones/ \
        src/ui/composants.cpp src/ui/ui.pri tests/tests_ui.pro
git commit -m "D-1 : icones Lucide (SVG, ISC), etat desactive, redessin au changement de theme"
```
