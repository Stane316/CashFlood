// ----------------------------------------------------------------------------
// theme.cpp
// Role : la feuille de style de l'application (voir theme.h).
// Module : UI (assemblage M8)   Auteur : Stane   Date : 02/12/2026
//          Refonte M8-U lot U-1 le 03/12/2026 : plus aucun nombre ni aucune
//          couleur ecrits dans les regles. Tout passe par des jetons nommes
//          (@espace-s, @typo-titre, @accent...), resolus par substituer_jetons().
// ----------------------------------------------------------------------------
#include "theme.h"

#include <QApplication>
#include <QColor>
#include <QCoreApplication>
#include <QFontDatabase>
#include <QObject>
#include <QPalette>
#include <QStringList>
#include <QStyle>
#include <QStyleFactory>
#include <QVector>
#include <QWidget>

#include <algorithm>

#include "ui/jetons.h"

// --- L'etat du theme (sprint 01) --------------------------------------------
namespace
{
// L'etat du theme : le jeu de couleurs courant et le mode qui l'a produit. Tout le reste
// du fichier le lit, et `appliquer()` est le SEUL endroit qui l'ecrit, ce qui garantit
// qu'aucun widget ne peut se retrouver avec une autre palette que celle de la feuille.
// C'est un objet unique a liaison interne, atteint par `etat()`, et non deux variables
// globales (Q-09, RT-13) : rien hors de ce fichier ne peut le lire ni l'ecrire.
struct EtatTheme
{
    Theme::Palette palette = Theme::Palette::claire();
    Theme::Mode mode = Theme::Mode::Clair;
};

EtatTheme &etat()
{
    static EtatTheme courant;
    return courant;
}

// Le porteur du signal : sa classe est declaree dans theme.h (sprint 06) parce que les
// appelants ont besoin de son type pour se connecter en syntaxe pointeur de fonction.
// Seule l'instance reste ici : elle nait avec le premier `notificateur()` et meurt avec
// le programme, ce qui garantit qu'une connexion ne peut jamais viser un objet detruit.
} // namespace

const Theme::Palette &Theme::palette_courante() { return etat().palette; }

Theme::Mode Theme::mode_courant() { return etat().mode; }

QString Theme::fondApplication()   { return etat().palette.fond_application; }
QString Theme::fondSurface()   { return etat().palette.fond_surface; }
QString Theme::fondLaterale()   { return etat().palette.fond_laterale; }
QString Theme::textePrincipal()   { return etat().palette.texte_principal; }
QString Theme::texteSecondaire()   { return etat().palette.texte_secondaire; }
QString Theme::texteSurLaterale()   { return etat().palette.texte_sur_laterale; }
QString Theme::texteSurFondPlein()   { return etat().palette.texte_sur_fond_plein; }
QString Theme::accent()   { return etat().palette.accent; }
QString Theme::accentTexte()   { return etat().palette.accent_texte; }
QString Theme::accentClair()   { return etat().palette.accent_clair; }
QString Theme::selection()     { return etat().palette.selection; }
QString Theme::positif()   { return etat().palette.positif; }
QString Theme::negatif()   { return etat().palette.negatif; }
QString Theme::negatifPlein()   { return etat().palette.negatif_plein; }
QString Theme::bordure()   { return etat().palette.bordure; }
QString Theme::bordureInteraction() { return etat().palette.bordure_interaction; }
QString Theme::accentSurvol()   { return etat().palette.accent_survol; }
QString Theme::fondLateraleSurvol()   { return etat().palette.fond_laterale_survol; }
QString Theme::texteSurLateraleFaible()   { return etat().palette.texte_sur_laterale_faible; }
QString Theme::texteSurLateraleEteint()   { return etat().palette.texte_sur_laterale_eteint; }
QString Theme::avertissement()   { return etat().palette.avertissement; }
QString Theme::alerte()   { return etat().palette.alerte; }
QString Theme::ombre()   { return etat().palette.ombre; }
QString Theme::reflet()   { return etat().palette.reflet; }
QString Theme::tuileHaut()   { return etat().palette.tuile_haut; }
QString Theme::tuileBas()   { return etat().palette.tuile_bas; }

// Les teintes de l'interrupteur clair / sombre (correctif 11). Un seul jeu, fixe, calcule
// une fois : il ne depend ni du mode ni d'un reglage de l'utilisateur.
const Theme::TeintesInterrupteur &Theme::interrupteur()
{
    static const TeintesInterrupteur teintes = TeintesInterrupteur::fixes();
    return teintes;
}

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
        { "@accent-texte", Theme::accentTexte() },
        { "@accent-survol", Theme::accentSurvol() },
        { "@accent-clair", Theme::accentClair() },
        { "@selection", Theme::selection() },
        { "@positif", Theme::positif() },
        { "@negatif", Theme::negatif() },
        { "@negatif-plein", Theme::negatifPlein() },
        { "@texte-sur-fond-plein", Theme::texteSurFondPlein() },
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
QMenu#menuDock::item:selected { background: @accent-clair; color: @accent-texte; }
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
/* C14 (13/12/2026) : cliquer dans le tableau allumait un anneau d'accent AUTOUR du
   tableau -- donc autour de toute la section. Le constat de Stane : « c'est la ligne
   uniquement qui doit s'illuminer ». Le focus garde donc exactement la bordure de repos :
   la ligne selectionnee porte seule l'information, et rien ne bouge d'un pixel au clic. */
QTableView:focus { border: 1px solid @bordure; }

/* --- Cases a cocher : le carre est une information d'interface, il prend donc la bordure
   d'interaction et le seuil de 3:1 (critere 5, lot U-6). */
QCheckBox::indicator {
    width: 16px; height: 16px; border: 1px solid @bordure-interaction;
    border-radius: @rayon-champ; background: @fond-surface;
}
QCheckBox::indicator:checked { background: @accent; border-color: @accent; }
QCheckBox::indicator:disabled { border-color: @bordure; background: @fond-application; }

/* Resume de la page des operations : la valeur d'un bloc (le solde, lui, porte sa
   variante soldePositif / soldeNegatif, appliquee par le code).
   PAS DE COULEUR ICI, et c'est une correction du sprint 01 : un selecteur d'ID gagne sur un
   selecteur d'attribut, donc `color` posé ici battait soldeNegatif et le solde restait noir.
   La couleur par defaut vient de `QLabel` (meme valeur), la variante gagne quand elle existe. */
QLabel#valeurResume {
    font-size: @typo-sous-titre; font-weight: @graisse-forte;
}

/* --- Listes ------------------------------------------------------------- */
QListWidget { outline: 0; }
/* C14 : meme correction que pour le tableau. Une liste qui prend le focus ne s'entoure
   plus d'accent ; c'est l'element selectionne qui le porte. */
QListWidget:focus { border: none; }

/* --- Barre d'etat ------------------------------------------------------- */
QStatusBar { background: @fond-surface; border-top: 1px solid @bordure; color: @texte-secondaire; }
QStatusBar::item { border: none; }

/* --- Variantes (sprint 01, refonte du theme) -----------------------------
   Une variante n'est PLUS une feuille posee sur un widget : c'est une PROPRIETE
   (`variante`) lue ici. Consequences, et c'est tout l'objet du sprint :
     - une seule source de couleurs : changer de theme remplace CETTE feuille ;
     - Qt repolit tous les widgets, donc chaque variante est reevaluee ;
     - 43 widgets cessent de porter une copie figee de leur apparence.
   Les selecteurs d'attribut sont plus specifiques que le selecteur de type : ils
   gagnent sur les regles generiques ci-dessus. C'est verifie par les tests.
   Prouve le 09/12/2026 sur Qt 5.12.12 : propriete posee avant show() et propriete
   posee apres show() + repolir donnent la MEME peinture au pixel. */
QPushButton[variante="boutonPrincipal"] {
    background: @accent; border: 1px solid @accent; border-radius: @rayon-bouton;
    color: @texte-sur-fond-plein; font-weight: @graisse-moyenne; padding: @espace-s @espace-l;
}
QPushButton[variante="boutonPrincipal"]:hover   { background: @accent-survol; border-color: @accent-survol; }
QPushButton[variante="boutonPrincipal"]:pressed { background: @accent-survol; }
QPushButton[variante="boutonPrincipal"]:focus   { border: @focus-anneau solid @texte-principal; }
/* Defaut trouve a la capture du 03/12 : un bouton principal desactive etait blanc sur
   bleu tres clair, donc illisible. Un bouton desactive doit se lire : il est gris. */
QPushButton[variante="boutonPrincipal"]:disabled {
    background: @fond-application; border-color: @bordure; color: @texte-secondaire;
}

QPushButton[variante="boutonDanger"] {
    background: @negatif-plein; border: 1px solid @negatif-plein; border-radius: @rayon-bouton;
    color: @texte-sur-fond-plein; font-weight: @graisse-moyenne; padding: @espace-s @espace-l;
}
QPushButton[variante="boutonDanger"]:hover   { border-color: @texte-principal; }
QPushButton[variante="boutonDanger"]:focus   { border: @focus-anneau solid @texte-principal; }
QPushButton[variante="boutonDanger"]:disabled {
    background: @fond-application; border-color: @bordure; color: @texte-secondaire;
}

QPushButton[variante="boutonSecondaire"] {
    background: @fond-surface; border: 1px solid @bordure; border-radius: @rayon-bouton;
    color: @texte-principal; padding: @espace-s @espace-l;
}
QPushButton[variante="boutonSecondaire"]:hover   { background: @selection; border-color: @accent; }
QPushButton[variante="boutonSecondaire"]:focus   { border: @focus-anneau solid @accent; }
QPushButton[variante="boutonSecondaire"]:disabled {
    background: @fond-application; border-color: @bordure; color: @texte-secondaire;
}

/* S8b : une bande de 12 px de marge interieure, pas 16. Le total restait une carte de
   63 px pour une seule ligne ; il en fait 51 et rend 12 px a la liste. */
QLabel[variante="soldeTotal"] {
    background: @fond-surface; border: 1px solid @bordure; border-radius: @rayon-carte;
    padding: @espace-m @espace-xl; font-size: @typo-titre; font-weight: @graisse-forte;
    color: @texte-principal;
}
QLabel[variante="soldePositif"] { color: @positif; font-size: @typo-sous-titre; font-weight: @graisse-forte; }
QLabel[variante="soldeNegatif"] { color: @negatif; font-size: @typo-sous-titre; font-weight: @graisse-forte; }
QLabel[variante="titreSection"] { font-size: @typo-sous-titre; font-weight: @graisse-forte; color: @texte-principal; }
/* Les deux variantes qui n'existaient pas avant le sprint 01, et qui laissaient donc une
   feuille VIDE : le titre du dialogue de suppression de compte n'etait pas style. */
QLabel[variante="titrePage"]     { font-size: @typo-titre; font-weight: @graisse-forte; color: @texte-principal; }
QLabel[variante="sousTitrePage"] { font-size: @typo-petit; color: @texte-secondaire; }
QLabel[variante="etiquetteSecondaire"] { color: @texte-secondaire; font-size: @typo-petit; }
QLabel[variante="etiquetteErreur"]     { color: @negatif; font-size: @typo-petit; }
/* Variantes de COULEUR seule : elles remplacent les feuilles locales qui figeaient une teinte
   sur un libelle (titre de graphique, chiffre du tableau de bord, reste a depenser). La
   police, elle, reste posee par le code quand elle a besoin des chiffres tabulaires. */
QLabel[variante="textePrincipal"]  { color: @texte-principal; }
QLabel[variante="couleurPositive"] { color: @positif; }
QLabel[variante="couleurNegative"] { color: @negatif; }
/* Barres de progression des budgets : la teinte dit l'etat, la feuille la porte. */
QProgressBar[variante="barrePositive"]::chunk      { background-color: @positif; }
QProgressBar[variante="barreAvertissement"]::chunk { background-color: @avertissement; }
QProgressBar[variante="barreDepassee"]::chunk      { background-color: @negatif; }

/* Chaque compte est une carte : fond de surface, bord discret, coins arrondis. */
QListWidget[variante="listeCartes"] { background: transparent; border: none; outline: 0; padding: 2px 0; }
/* C14 : la page Comptes allumait la bordure de la LISTE entiere des qu'un compte etait
   selectionne. La liste garde sa mise en page (meme rembourrage), sans anneau. */
QListWidget[variante="listeCartes"]:focus { border: none; padding: 2px 0; }
QListWidget[variante="listeCartes"]::item {
    background: @fond-surface; border: 1px solid @bordure; border-radius: @rayon-carte; margin: 3px 0;
}
QListWidget[variante="listeCartes"]::item:hover    { border: 1px solid @accent; }
QListWidget[variante="listeCartes"]::item:selected { background: @accent-clair; border: 1px solid @accent; }

/* Messages d'action (C5). Le selecteur garde l'identifiant `messageAction` ET l'attribut :
   sans l'identifiant, la regle QFrame#messageAction ci-dessus (plus specifique) gagnerait
   et la variante ne s'appliquerait pas. */
QFrame#messageAction[variante="messageSucces"] {
    background: @accent-clair; border: 1px solid @accent; border-radius: @rayon-bouton;
}
QFrame#messageAction[variante="messageSucces"] QLabel { color: @texte-principal; font-size: @typo-petit; }
QFrame#messageAction[variante="messageAvertissement"] {
    background: @fond-surface; border: 1px solid @avertissement; border-radius: @rayon-bouton;
}
QFrame#messageAction[variante="messageAvertissement"] QLabel { color: @avertissement; font-size: @typo-petit; }
QFrame#messageAction[variante="messageErreur"] {
    background: @fond-surface; border: 1px solid @negatif; border-radius: @rayon-bouton;
}
QFrame#messageAction[variante="messageErreur"] QLabel { color: @negatif; font-size: @typo-petit; }

/* --- Variantes du sprint 05 (reglages et tableau de bord, 10/12/2026) ------
   Quatre familles seulement, et chacune a une raison d'exister :

   carteChoix     la carte d'apparence (Système / Clair / Sombre). Elle se dessine
                  comme une carte (`#carte`) mais doit dire laquelle est active :
                  bordure d'accent epaisse ET fond d'accent clair. Deux signaux, pas
                  un : la couleur seule ne suffit pas (WCAG 1.4.1), et la bordure
                  epaisse se voit meme sur un ecran mal regle.
   carteSensible  la zone des operations irreversibles. C'est la SEULE surface du
                  produit qui porte une bordure rouge. Le rouge est un signal, pas
                  une decoration : il n'apparait que sur cette carte.
   titreSensible  le titre de cette zone, en rouge lui aussi (le texte, pas le fond).
   montantKpi     le grand chiffre d'une carte d'indicateur du tableau de bord.
                  Variantes positive/negative pour le flux net : le SIGNE est aussi
                  ecrit dans le texte (« + » / « - »), la couleur ne porte jamais
                  l'information seule.
   ------------------------------------------------------------------------- */
QAbstractButton[variante="carteChoix"] {
    background: @fond-surface; border: 1px solid @bordure; border-radius: @rayon-carte;
    text-align: left;
}
QAbstractButton[variante="carteChoix"]:hover { border: 1px solid @bordure-interaction; }
QAbstractButton[variante="carteChoix"]:focus { border: 2px solid @accent; }

/* --- C14 : le type d'une operation (Depense / Revenu) --------------------
   Deux boutons radio nus se lisaient comme du texte : personne ne voyait qu'il fallait
   choisir. Ils deviennent deux pastilles de la taille d'un bouton, la choisie remplie en
   accent avec son texte en clair. La pastille ronde native est masquee : le remplissage
   dit deja l'etat, et deux signaux pour une seule information se contredisent.
   Le texte passe en `@fond-surface` sur le fond d'accent : 4,5:1 garanti par la palette
   (accent / fond-surface), pas une couleur choisie a l'oeil. */
QRadioButton[variante="typeOperation"] {
    background: @fond-surface; border: 1px solid @bordure-interaction;
    border-radius: @rayon-bouton; padding: @espace-s @espace-l;
    color: @texte-secondaire; font-weight: @graisse-moyenne;
}
QRadioButton[variante="typeOperation"]:hover {
    border-color: @accent; color: @texte-principal;
}
QRadioButton[variante="typeOperation"]:checked {
    background: @accent; border-color: @accent;
    color: @fond-surface; font-weight: @graisse-forte;
}
QRadioButton[variante="typeOperation"]::indicator {
    image: none; width: 0; height: 0; margin: 0; border: none; background: transparent;
}
QAbstractButton[variante="carteChoix"][actif="true"] {
    background: @accent-clair; border: 2px solid @accent;
}

QFrame[variante="carteSensible"] {
    background: @fond-surface; border: 1px solid @negatif; border-radius: @rayon-carte;
}
QLabel[variante="titreSensible"] {
    font-size: @typo-sous-titre; font-weight: @graisse-forte; color: @negatif;
}

QLabel[variante="montantKpi"] {
    font-size: @typo-titre; font-weight: @graisse-forte; color: @texte-principal;
}
QLabel[variante="montantKpiPositif"] {
    font-size: @typo-titre; font-weight: @graisse-forte; color: @positif;
}
QLabel[variante="montantKpiNegatif"] {
    font-size: @typo-titre; font-weight: @graisse-forte; color: @negatif;
}
/* La variation « +12 % par rapport au mois dernier » : petite, et toujours accompagnee
   d'un mot (« en hausse », « en baisse ») pour ne pas dependre de la couleur ni d'une
   fleche seule. */
QLabel[variante="variationKpi"] { font-size: @typo-petit; color: @texte-secondaire; }
/* Le libelle d'une carte d'indicateur : plus petit que le chiffre, plus soutenu qu'une
   etiquette secondaire — c'est lui qui nomme l'indicateur. */
QLabel[variante="libelleKpi"] {
    font-size: @typo-petit; font-weight: @graisse-moyenne; color: @texte-secondaire;
}
/* Un cadre de carte cliquable (indicateur qui mene quelque part) : la seule difference
   avec une carte ordinaire est le survol, qui dit « ceci se clique ». */
QFrame#carteKpiCliquable:hover { border: 1px solid @accent; }

/* --- Notifications ephemeres (sprint 07, N-6) -------------------------------
   Un toast a la surface d'une carte, et une BORDURE GAUCHE coloree qui dit la nature du
   message. La couleur ne porte jamais l'information seule : chaque variante affiche aussi
   un mot ecrit (« Enregistre », « Attention »...), pose par toast.cpp. */
QFrame#toast {
    background: @fond-surface;
    border-radius: @rayon-carte;
}
/* La barre de gauche prend la teinte de la variante, et sa largeur est un JETON
   (@espace-xs = 4 px) : aucun nombre ecrit ici, comme partout ailleurs dans cette feuille.
   Le cadre n'a pas d'autre bordure : la barre coloree suffit a detacher le toast du fond,
   et un liseré gris de plus l'alourdirait. */
QFrame#toast[variante="toastSucces"]        { border-left: @espace-xs solid @positif; }
QFrame#toast[variante="toastInfo"]          { border-left: @espace-xs solid @accent; }
QFrame#toast[variante="toastAvertissement"] { border-left: @espace-xs solid @avertissement; }
QFrame#toast[variante="toastErreur"]        { border-left: @espace-xs solid @negatif; }
QLabel#toastMot {
    font-size: @typo-micro; font-weight: @graisse-forte; color: @texte-secondaire;
}
QLabel#toastTexte { font-size: @typo-petit; color: @texte-principal; }
QPushButton#toastAction {
    border: none; background: transparent; padding: 0;
    color: @accent; font-size: @typo-petit; font-weight: @graisse-moyenne;
}
QPushButton#toastAction:hover { text-decoration: underline; }
)"));
}

void Theme::appliquer_variante(QWidget *widget, const QString &variante)
{
    if (widget == nullptr) {
        return;
    }

    // On pose une PROPRIETE, on ne pose plus de feuille. Les regles qui la lisent sont
    // dans feuille_de_style(), section « Variantes ». Trois consequences :
    //   1. changer de theme remplace UNE feuille, et Qt repolit tous les widgets ;
    //   2. un widget ne porte plus de copie figee de son apparence ;
    //   3. ajouter une variante ne demande plus de toucher au code des appelants.
    //
    // Le repolish est INDISPENSABLE quand la propriete change apres l'affichage : Qt
    // evalue les selecteurs d'attribut au moment du polissage. Mesure du 09/12/2026 sur
    // Qt 5.12.12 : sans ces deux lignes, la propriete posee apres show() ne change rien ;
    // avec, la peinture est identique au pixel a celle d'une propriete posee avant show().
    widget->setProperty("variante", variante);
    if (widget->style() != nullptr) {
        widget->style()->unpolish(widget);
        widget->style()->polish(widget);
    }
    widget->update();
}

void Theme::appliquer(Mode mode)
{
    etat().mode = mode;
    etat().palette = (mode == Mode::Sombre) ? Palette::sombre() : Palette::claire();

    auto *application = qobject_cast<QApplication *>(QCoreApplication::instance());
    if (application == nullptr) {
        // Cas des tests qui n'ouvrent pas de QApplication : l'etat du theme est pose,
        // la feuille reste disponible, et rien ne plante.
        return;
    }

    // L'ordre compte, et il est celui du document D-0 : la police AVANT la feuille, sinon
    // les QFont() crees par le code (graphiques, modeles, QPainter) gardent la police
    // systeme et le produit affiche deux polices differentes.
    application->setFont(police_produit());
    application->setPalette(palette_qt(etat().palette));
    application->setStyleSheet(feuille_de_style());

    // Ceux qui dessinent au QPainter (icones, graphiques, dock) ne sont pas repeints par
    // la feuille : ils ecoutent ce signal.
    if (auto *porteur = qobject_cast<NotificateurTheme *>(notificateur())) {
        porteur->annoncer();
    }
}

QFont Theme::police_produit()
{
    // La famille est la premiere INSTALLEE sur la machine, parmi celles du produit. On
    // n'impose pas une police absente : Qt retomberait sur une autre sans le dire.
    QFont police;
    const QStringList familles { QStringLiteral("Segoe UI"), QStringLiteral("Noto Sans"),
                                 QStringLiteral("DejaVu Sans") };
    const QStringList installees = QFontDatabase().families();
    for (const QString &famille : familles) {
        if (installees.contains(famille, Qt::CaseInsensitive)) {
            police.setFamily(famille);
            break;
        }
    }
    if (police.family().isEmpty()) {
        police = QApplication::font();
    }

    // PAS de taille ici, volontairement. Fixer la taille (Jetons::Typo::base) changerait
    // TOUT texte que la feuille ne couvre pas : infobulles, menus natifs, texte des
    // graphiques — mesure du 09/12/2026, banc de captures : 392 pixels differents dans
    // l'infobulle du dock, et le critere du sprint est « aucun pixel modifie en mode
    // clair ». La typographie (taille, graisse) est une decision de design, elle viendra
    // avec l'ecran qui la demande, pas avec le socle.
    return police;
}

QPalette Theme::palette_qt(const Palette &palette)
{
    // La feuille ne couvre pas tout : menus natifs, infobulles, textes d'exemple, quelques
    // parties de QSpinBox et de QCalendarWidget sont peints par le style. En clair cela
    // passe inapercu ; en sombre on aurait des ilots blancs. Cette palette est donc la
    // meme verite que la feuille, dite dans l'autre vocabulaire de Qt.
    QPalette qt;
    qt.setColor(QPalette::Window, QColor(palette.fond_application));
    qt.setColor(QPalette::WindowText, QColor(palette.texte_principal));
    qt.setColor(QPalette::Base, QColor(palette.fond_surface));
    qt.setColor(QPalette::AlternateBase, QColor(palette.fond_application));
    qt.setColor(QPalette::Text, QColor(palette.texte_principal));
    qt.setColor(QPalette::Button, QColor(palette.fond_surface));
    qt.setColor(QPalette::ButtonText, QColor(palette.texte_principal));
    qt.setColor(QPalette::BrightText, QColor(palette.texte_sur_fond_plein));
    qt.setColor(QPalette::Highlight, QColor(palette.accent));
    qt.setColor(QPalette::HighlightedText, QColor(palette.texte_sur_fond_plein));
    qt.setColor(QPalette::ToolTipBase, QColor(palette.fond_surface));
    qt.setColor(QPalette::ToolTipText, QColor(palette.texte_principal));
    qt.setColor(QPalette::PlaceholderText, QColor(palette.texte_secondaire));
    qt.setColor(QPalette::Light, QColor(palette.fond_surface));
    qt.setColor(QPalette::Midlight, QColor(palette.fond_application));
    qt.setColor(QPalette::Mid, QColor(palette.bordure_interaction));
    qt.setColor(QPalette::Dark, QColor(palette.bordure));
    qt.setColor(QPalette::Shadow, QColor(palette.texte_secondaire));
    qt.setColor(QPalette::Link, QColor(palette.accent_texte));

    // Les etats desactives : un texte grise doit rester LISIBLE (c'est le defaut corrige
    // par le bouton principal desactive, cf. feuille de style).
    qt.setColor(QPalette::Disabled, QPalette::Text, QColor(palette.texte_secondaire));
    qt.setColor(QPalette::Disabled, QPalette::WindowText, QColor(palette.texte_secondaire));
    qt.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(palette.texte_secondaire));
    qt.setColor(QPalette::Disabled, QPalette::Base, QColor(palette.fond_application));
    qt.setColor(QPalette::Disabled, QPalette::Highlight, QColor(palette.bordure));
    qt.setColor(QPalette::Disabled, QPalette::HighlightedText, QColor(palette.texte_secondaire));
    return qt;
}

NotificateurTheme *Theme::notificateur()
{
    static NotificateurTheme porteur;
    return &porteur;
}

// Plus de #include "theme.moc" : la classe a Q_OBJECT vit dans theme.h, que qmake
// passe deja a moc dans chacun des projets qui compilent ce fichier.
