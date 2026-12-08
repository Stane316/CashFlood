// ----------------------------------------------------------------------------
// theme.cpp
// Role : la feuille de style de l'application (voir theme.h).
// Module : UI (assemblage M8)   Auteur : Stane   Date : 02/12/2026
//          Refonte M8-U lot U-1 le 03/12/2026 : plus aucun nombre ni aucune
//          couleur ecrits dans les regles. Tout passe par des jetons nommes
//          (@espace-s, @typo-titre, @accent...), resolus par substituer_jetons().
// ----------------------------------------------------------------------------
#include "theme.h"

#include <QStringList>
#include <QVector>

#include <algorithm>
#include <QStyle>
#include <QWidget>

#include "ui/jetons.h"

// --- Palette : definitions (la seule liste de couleurs du produit) ----------
QString Theme::fondApplication()   { return QStringLiteral("#f4f6fb"); }
QString Theme::fondSurface()   { return QStringLiteral("#ffffff"); }
QString Theme::fondLaterale()   { return QStringLiteral("#151a23"); }
QString Theme::textePrincipal()   { return QStringLiteral("#111827"); }
// Mesure du 03/12/2026 (critere 5) : #6b7280 sur #f4f6fb donne 4,47:1, sous le
// seuil de 4,5:1 ; #6b7280 sur #eef2ff donne 4,32:1. #575f6b donne 5,97:1 et 5,77:1.
// C'est pour cela, et pour cela seulement, que la teinte a change.
QString Theme::texteSecondaire()   { return QStringLiteral("#575f6b"); }
QString Theme::texteSurLaterale()   { return QStringLiteral("#e5e7eb"); }
QString Theme::texteSurFondPlein()   { return QStringLiteral("#ffffff"); }
QString Theme::accent()   { return QStringLiteral("#4f46e5"); }
QString Theme::accentClair()   { return QStringLiteral("#eef2ff"); }
// Fond d'une ligne selectionnee. Plus soutenu que accentClair : dans un tableau sans
// grille, #eef2ff sur blanc ne se distinguait pas (mesure du 03/12, page Transactions).
QString Theme::selection()     { return QStringLiteral("#dfe3ff"); }
QString Theme::positif()   { return QStringLiteral("#047857"); }
QString Theme::negatif()   { return QStringLiteral("#b91c1c"); }
QString Theme::bordure()   { return QStringLiteral("#e5e7eb"); }
// Mesure du 05/12/2026 (lot U-6) : 3,64:1 sur blanc, 3,37:1 sur #f4f6fb. C'est la teinte la
// plus claire qui tienne le seuil de 3:1 sur LES DEUX fonds du produit.
QString Theme::bordureInteraction() { return QStringLiteral("#7d8794"); }
QString Theme::accentSurvol()   { return QStringLiteral("#4338ca"); }
QString Theme::fondLateraleSurvol()   { return QStringLiteral("#1f2632"); }
QString Theme::texteSurLateraleFaible()   { return QStringLiteral("#b6bec9"); }
// Mesure du 03/12/2026 (critere 5) : #6b7280 sur #151a23 ne donne que 3,61:1,
// insuffisant pour du texte reel (pied de barre laterale). #8b95a5 donne 5,76:1.
QString Theme::texteSurLateraleEteint()   { return QStringLiteral("#8b95a5"); }
QString Theme::avertissement()   { return QStringLiteral("#92400e"); }
// Meme valeur que la premiere teinte de la palette des categories, et c'est assume : l'une est
// un choix de l'utilisateur, l'autre un etat du produit. Les deux jetons sont independants,
// donc l'un peut changer sans l'autre, et le dock ne designe plus une couleur de categorie.
QString Theme::alerte()   { return QStringLiteral("#ff453a"); }

namespace
{
// Table unique des substitutions : c'est le seul endroit ou un jeton devient une
// valeur. Ajouter un jeton = ajouter une ligne ici, et une dans jetons.h.
QString substituer_jetons(QString modele)
{
    struct Substitution
    {
        const char *jeton;
        QString valeur;
    };

    const Substitution table[] = {
        // --- Espacement (grille de 4 px) ---
        { "@espace-xs", Jetons::px(Jetons::Espace::xs) },
        { "@espace-s", Jetons::px(Jetons::Espace::s) },
        { "@espace-m", Jetons::px(Jetons::Espace::m) },
        { "@espace-l", Jetons::px(Jetons::Espace::l) },
        { "@espace-xl", Jetons::px(Jetons::Espace::xl) },
        { "@espace-xxl", Jetons::px(Jetons::Espace::xxl) },
        // --- Rayons ---
        { "@rayon-bouton", Jetons::px(Jetons::Rayon::bouton) },
        { "@rayon-champ", Jetons::px(Jetons::Rayon::champ) },
        { "@rayon-carte", Jetons::px(Jetons::Rayon::carte) },
        // --- Typographie ---
        { "@typo-micro", Jetons::px(Jetons::Typo::micro) },
        { "@typo-petit", Jetons::px(Jetons::Typo::petit) },
        { "@typo-base", Jetons::px(Jetons::Typo::base) },
        { "@typo-sous-titre", Jetons::px(Jetons::Typo::sous_titre) },
        { "@typo-titre", Jetons::px(Jetons::Typo::titre) },
        { "@typo-grand-titre", Jetons::px(Jetons::Typo::grand_titre) },
        { "@graisse-normale", QString::number(Jetons::Typo::normale) },
        { "@graisse-moyenne", QString::number(Jetons::Typo::moyen) },
        { "@graisse-forte", QString::number(Jetons::Typo::fort) },
        // --- Focus ---
        { "@focus-anneau", Jetons::px(Jetons::Focus::anneau) },
        // --- Couleurs (roles) ---
        { "@fond-application", Theme::fondApplication() },
        { "@fond-surface", Theme::fondSurface() },
        { "@fond-laterale", Theme::fondLaterale() },
        { "@fond-laterale-survol", Theme::fondLateraleSurvol() },
        { "@texte-principal", Theme::textePrincipal() },
        { "@texte-secondaire", Theme::texteSecondaire() },
        { "@texte-sur-laterale", Theme::texteSurLaterale() },
        { "@texte-laterale-faible", Theme::texteSurLateraleFaible() },
        { "@texte-laterale-eteint", Theme::texteSurLateraleEteint() },
        { "@accent", Theme::accent() },
        { "@accent-survol", Theme::accentSurvol() },
        { "@accent-clair", Theme::accentClair() },
        { "@selection", Theme::selection() },
        { "@positif", Theme::positif() },
        { "@negatif", Theme::negatif() },
        { "@avertissement", Theme::avertissement() },
        { "@bordure", Theme::bordure() },
        { "@bordure-interaction", Theme::bordureInteraction() },
    };

    // Piege mesure le 03/12/2026 : « @accent » est un prefixe de « @accent-clair ».
    // En remplacant dans l'ordre du tableau, @accent-clair devenait « #4f46e5-clair »
    // et Qt refusait la couleur (QCssParser::parseHexColor: Unknown color name).
    // On remplace donc TOUJOURS le jeton le plus long d'abord.
    QVector<Substitution> ordonnees;
    const int nombre = int(sizeof(table) / sizeof(table[0]));
    for (int i = 0; i < nombre; ++i) {
        ordonnees.append(table[i]);
    }

    std::sort(ordonnees.begin(), ordonnees.end(),
              [](const Substitution &gauche, const Substitution &droite) {
                  return qstrlen(gauche.jeton) > qstrlen(droite.jeton);
              });

    for (const Substitution &substitution : ordonnees) {
        modele.replace(QLatin1String(substitution.jeton), substitution.valeur);
    }

    return modele;
}
}

QString Theme::feuille_de_style()
{
    return substituer_jetons(QStringLiteral(R"(
/* --- Base --------------------------------------------------------------- */
QWidget {
    color: @texte-principal;
    font-family: "Segoe UI", "Noto Sans", "DejaVu Sans", sans-serif;
    font-size: @typo-base;
}

QMainWindow, QWidget#zoneCentrale, QWidget#PageComptes { background: @fond-application; }

/* --- Barre de navigation du bas (C11, S8a) ------------------------------ */
/* Le conteneur et le dock ne peignent AUCUN fond : le panneau translucide et les tuiles
   sont dessines a la main dans dock.cpp, parce que la feuille de style ne sait ni arrondir
   deux couches l'une sur l'autre ni dessiner une ombre douce. */
QWidget#barreNavigation, QWidget#dockNavigation { background: transparent; }

/* Les zones cliquables posees sur chaque element ne peignent rien : elles portent le clic,
   le focus et le clavier, et le dock dessine a leur place (y compris l'anneau de focus). */
QToolButton#boutonDestination {
    background: transparent; border: none; outline: none;
}

/* Le menu contextuel d'une destination : la meme famille que le panneau, sans le flou
   (Qt 5.15 ne sait pas flouter l'arriere-plan d'un menu). Declare ici pour qu'aucune
   couleur ne vive hors de theme.cpp. */
QMenu#menuDock {
    background: @fond-surface; border: 1px solid @bordure;
    border-radius: @rayon-bouton; padding: @espace-xs;
}
QMenu#menuDock::item {
    padding: @espace-xs @espace-m; border-radius: @espace-xs; color: @texte-principal;
}
QMenu#menuDock::item:selected { background: @accent-clair; color: @accent; }
QMenu#menuDock::item:disabled { color: @texte-secondaire; }
QMenu#menuDock::separator { height: 1px; background: @bordure; margin: @espace-xs @espace-s; }

/* La marque, remontee de la barre laterale dans l'en-tete. */
QLabel#marqueFenetre {
    color: @texte-secondaire; font-size: @typo-micro; letter-spacing: 1px;
}

/* --- En-tete de page ----------------------------------------------------- */
QLabel#titrePage   { font-size: @typo-titre; font-weight: @graisse-forte; color: @texte-principal; }
QLabel#sousTitrePage { font-size: @typo-petit; color: @texte-secondaire; }

/* --- Dialogues ---------------------------------------------------------- */
QDialog { background: @fond-application; }
QLabel { color: @texte-principal; }
QLabel#etiquetteErreur { color: @negatif; font-size: @typo-petit; font-weight: @graisse-moyenne; }
/* Erreur placee SOUS le champ concerne (C3, lot U-2) : discrete mais lisible. */
QLabel#erreurChamp { color: @negatif; font-size: @typo-petit; padding-top: @espace-xs; }
QLabel#aideChamp   { color: @texte-secondaire; font-size: @typo-petit; padding-top: @espace-xs; }

/* --- Cartes ------------------------------------------------------------- */
QFrame#carte {
    background: @fond-surface; border: 1px solid @bordure; border-radius: @rayon-carte;
}

/* --- Etat vide (C6, lot U-4) -------------------------------------------- */
QWidget#etatVide {
    background: @fond-surface; border: 1px solid @bordure; border-radius: @rayon-carte;
}
QLabel#titreEtatVide {
    font-size: @typo-sous-titre; font-weight: @graisse-moyenne; color: @texte-principal;
}
QLabel#explicationEtatVide {
    font-size: @typo-petit; color: @texte-secondaire;
}

/* --- Message d'action (C5, lot U-4) ------------------------------------- */
QFrame#messageAction { border-radius: @rayon-bouton; border: 1px solid transparent; }
QLabel#messageActionTexte { font-size: @typo-petit; }

/* --- Page comptes ------------------------------------------------------- */
QLabel#nomCompte    { font-size: @typo-sous-titre; font-weight: @graisse-moyenne;
                      color: @texte-principal; }
QLabel#soldeCompte  { font-size: @typo-sous-titre; font-weight: @graisse-forte; }
QLabel#soldeTotal   { font-size: @typo-titre; font-weight: @graisse-forte;
                      color: @texte-principal; }
QLabel#etiquetteSecondaire { font-size: @typo-petit; color: @texte-secondaire; }
QLabel#etiquetteListeVide  { font-size: @typo-petit; color: @texte-secondaire; }

/* --- Boutons ------------------------------------------------------------ */
QPushButton {
    background: @fond-surface; border: 1px solid @bordure; border-radius: @rayon-bouton;
    padding: @espace-s @espace-l; color: @texte-principal;
}
QPushButton:hover   { background: @accent-clair; border-color: @accent; }
QPushButton:pressed { background: @accent-clair; }
QPushButton:disabled { color: @texte-secondaire; border-color: @bordure;
                       background: @fond-application; }
/* Anneau de focus : 2 px d'accent, sans changer la geometrie du bouton
   (le rembourrage perd exactement l'epaisseur gagnee par la bordure). */
QPushButton:focus {
    border: @focus-anneau solid @accent;
    padding: @espace-xs @espace-m;
}

/* --- Champs -------------------------------------------------------------
   QSpinBox est volontairement ABSENT de ces regles : des qu'une feuille de style touche un
   compteur, Qt cesse de dessiner ses deux fleches (elles exigeraient des images) et le champ
   ressemble a une zone de texte morte. Mesure du 03/12/2026 (lot L8, dialogue des reglages) :
   sans feuille, fleches visibles ; avec la feuille du produit, fleches absentes ; avec une
   regle de fleches ajoutee, toujours absentes. Le compteur garde donc l'apparence native, et
   l'ecart est inscrit au registre pour un correctif a base d'icones. */
QLineEdit, QComboBox, QDateEdit {
    background: @fond-surface; border: 1px solid @bordure-interaction; border-radius: @rayon-champ;
    padding: @espace-s @espace-m; selection-background-color: @accent;
    selection-color: @fond-surface;
}
QLineEdit:focus, QComboBox:focus, QDateEdit:focus {
    border: @focus-anneau solid @accent;
    padding: @espace-xs @espace-m;
}
QLineEdit:disabled, QComboBox:disabled, QDateEdit:disabled {
    background: @fond-application; color: @texte-secondaire;
}

/* --- Tableau (C8 lot L1, C9 lot L3) --------------------------------------
   Les regles visent QTableView, donc aussi QTableWidget (qui en herite) : un seul
   style pour les deux composants, c'est ce qui garantit qu'ils ne divergent pas. */
QTableView {
    background: @fond-surface; border: 1px solid @bordure;
    border-radius: @rayon-carte; outline: 0;
    alternate-background-color: @fond-application;
    selection-background-color: @selection;
    selection-color: @texte-principal;
}
QTableView::item { padding: @espace-s @espace-m; border: none; }
QTableView::item:selected { background: @selection; color: @texte-principal; }
QHeaderView::section {
    background: @fond-application; color: @texte-secondaire;
    font-size: @typo-petit; font-weight: @graisse-moyenne;
    padding: @espace-s @espace-m; border: none;
    border-bottom: 1px solid @bordure;
}
QTableView:focus { border: @focus-anneau solid @accent; }

/* --- Cases a cocher : le carre est une information d'interface, il prend donc la bordure
   d'interaction et le seuil de 3:1 (critere 5, lot U-6). */
QCheckBox::indicator {
    width: 16px; height: 16px; border: 1px solid @bordure-interaction;
    border-radius: @rayon-champ; background: @fond-surface;
}
QCheckBox::indicator:checked { background: @accent; border-color: @accent; }
QCheckBox::indicator:disabled { border-color: @bordure; background: @fond-application; }

/* Resume de la page des operations : la valeur d'un bloc (le solde, lui, porte sa
   variante soldePositif / soldeNegatif, appliquee par le code). */
QLabel#valeurResume {
    font-size: @typo-sous-titre; font-weight: @graisse-forte; color: @texte-principal;
}

/* --- Listes ------------------------------------------------------------- */
QListWidget { outline: 0; }
QListWidget:focus { border: @focus-anneau solid @accent; border-radius: @rayon-carte; }

/* --- Barre d'etat ------------------------------------------------------- */
QStatusBar { background: @fond-surface; border-top: 1px solid @bordure; color: @texte-secondaire; }
QStatusBar::item { border: none; }
)"));
}

void Theme::appliquer_variante(QWidget *widget, const QString &variante)
{
    if (widget == nullptr) {
        return;
    }

    QString feuille;
    if (variante == QLatin1String("boutonPrincipal")) {
        feuille = QStringLiteral(
            "QPushButton { background: @accent; border: 1px solid @accent;"
            " border-radius: @rayon-bouton; color: @fond-surface;"
            " font-weight: @graisse-moyenne; padding: @espace-s @espace-l; }"
            "QPushButton:hover { background: @accent-survol; border-color: @accent-survol; }"
            "QPushButton:pressed { background: @accent-survol; }"
            "QPushButton:disabled { background: @fond-application;"
            " border-color: @bordure; color: @texte-secondaire; }"
            "QPushButton:focus { border: @focus-anneau solid @texte-principal; }"
            // Defaut trouve a la capture du 03/12 : un bouton principal desactive etait
            // blanc sur bleu tres clair, donc illisible. Un bouton desactive doit se
            // lire : il est gris, pas efface.
            "QPushButton:disabled { background: @fond-application; border-color: @bordure;"
            " color: @texte-secondaire; }");
    } else if (variante == QLatin1String("boutonDanger")) {
        feuille = QStringLiteral(
            "QPushButton { background: @negatif; border: 1px solid @negatif;"
            " border-radius: @rayon-bouton; color: @fond-surface;"
            " font-weight: @graisse-moyenne; padding: @espace-s @espace-l; }"
            "QPushButton:hover { background: @negatif; border-color: @texte-principal; }"
            "QPushButton:focus { border: @focus-anneau solid @texte-principal; }"
            "QPushButton:disabled { background: @fond-application; border-color: @bordure;"
            " color: @texte-secondaire; }");
    } else if (variante == QLatin1String("boutonSecondaire")) {
        feuille = QStringLiteral(
            "QPushButton { background: @fond-surface; border: 1px solid @bordure;"
            " border-radius: @rayon-bouton; color: @texte-principal;"
            " padding: @espace-s @espace-l; }"
            "QPushButton:hover { background: @selection; border-color: @accent; }"
            "QPushButton:focus { border: @focus-anneau solid @accent; }"
            "QPushButton:disabled { background: @fond-application;"
            " border-color: @bordure; color: @texte-secondaire; }"
            "QPushButton:disabled { background: @fond-application; border-color: @bordure;"
            " color: @texte-secondaire; }");
    } else if (variante == QLatin1String("soldeTotal")) {
        feuille = QStringLiteral(
            // S8b : une bande de 12 px de marge interieure, pas 16. Le total restait une
            // carte de 63 px pour une seule ligne ; il en fait 51 et rend 12 px a la liste.
            "QLabel { background: @fond-surface; border: 1px solid @bordure;"
            " border-radius: @rayon-carte; padding: @espace-m @espace-xl;"
            " font-size: @typo-titre; font-weight: @graisse-forte; color: @texte-principal; }");
    } else if (variante == QLatin1String("listeCartes")) {
        // Chaque compte est une carte : fond blanc, bord discret, coins arrondis,
        // survol et selection discrets. La liste elle-meme laisse voir la page.
        feuille = QStringLiteral(
                      "QListWidget { background: transparent; border: none; outline: 0;"
                      " padding: 2px 0; }"
                      "QListWidget:focus { border: @focus-anneau solid @accent;"
                      " border-radius: @rayon-carte; padding: 2px 0; }"
                      // S8b : les cartes s'alignent sur les gouttieres de la page (plus de
                      // debord de 2 px a gauche et a droite qui cassait l'axe du titre).
                      "QListWidget::item { background: @fond-surface; border: 1px solid @bordure;"
                      " border-radius: @rayon-carte; margin: 3px 0; }"
                      "QListWidget::item:hover { border: 1px solid @accent; }"
                      "QListWidget::item:selected { background: @accent-clair;"
                      " border: 1px solid @accent; }");
    } else if (variante == QLatin1String("soldePositif")) {
        feuille = QStringLiteral("QLabel { color: @positif; font-size: @typo-sous-titre;"
                                 " font-weight: @graisse-forte; }");
    } else if (variante == QLatin1String("soldeNegatif")) {
        feuille = QStringLiteral("QLabel { color: @negatif; font-size: @typo-sous-titre;"
                                 " font-weight: @graisse-forte; }");
    } else if (variante == QLatin1String("titreSection")) {
        // L9 (M5-U-2) : le titre d'un bloc dans une page de reglages. Meme graisse que les
        // soldes, meme encre : un bloc se lit avant son contenu, sans crier plus fort que
        // l'en-tete de l'ecran.
        feuille = QStringLiteral("QLabel { font-size: @typo-sous-titre;"
                                 " font-weight: @graisse-forte; color: @texte-principal; }");
    } else if (variante == QLatin1String("etiquetteSecondaire")) {
        feuille = QStringLiteral("QLabel { color: @texte-secondaire; font-size: @typo-petit; }");
    } else if (variante == QLatin1String("etiquetteErreur")) {
        feuille = QStringLiteral("QLabel { color: @negatif; font-size: @typo-petit; }");
    } else if (variante == QLatin1String("messageSucces")) {
        feuille = QStringLiteral(
            "QFrame#messageAction { background: @accent-clair; border: 1px solid @accent;"
            " border-radius: @rayon-bouton; }"
            "QFrame#messageAction QLabel { color: @texte-principal; font-size: @typo-petit; }");
    } else if (variante == QLatin1String("messageAvertissement")) {
        feuille = QStringLiteral(
            "QFrame#messageAction { background: @fond-surface; border: 1px solid @avertissement;"
            " border-radius: @rayon-bouton; }"
            "QFrame#messageAction QLabel { color: @avertissement; font-size: @typo-petit; }");
    } else if (variante == QLatin1String("messageErreur")) {
        feuille = QStringLiteral(
            "QFrame#messageAction { background: @fond-surface; border: 1px solid @negatif;"
            " border-radius: @rayon-bouton; }"
            "QFrame#messageAction QLabel { color: @negatif; font-size: @typo-petit; }");
    }

    widget->setStyleSheet(substituer_jetons(feuille));
}
