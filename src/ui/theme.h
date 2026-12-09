// ----------------------------------------------------------------------------
// theme.h
// Role : l'unique endroit ou vivent les couleurs et la feuille de style de l'application.
// Module : UI (assemblage M8)   Auteur : Stane   Date : 02/12/2026
// Remarque : aucune autre classe n'ecrit de couleur en dur. Changer l'identite visuelle du
//            logiciel doit se faire ici, et nulle part ailleurs (regle RT-02 appliquee au
//            style, comme formater_montant() l'est aux montants).
// ----------------------------------------------------------------------------
#ifndef THEME_H
#define THEME_H

#include <QFont>
#include <QObject>
#include <QPalette>
#include <QString>

#include "ui/palette.h"

class QWidget;

// --- Le porteur du signal de changement de theme (sprint 06) ----------------
// Il est declare ICI, et non plus dans theme.cpp, pour une seule raison : la
// connexion typee. `&NotificateurTheme::theme_change` est verifie a la
// compilation, la ou `SIGNAL(theme_change())` n'etait verifie qu'a l'execution ;
// il faut donc que le type du signal soit visible dans les fichiers qui
// ecoutent. L'instance, elle, reste interne a theme.cpp : personne ne peut en
// creer une seconde, ni reinitialiser le theme en douce.
class NotificateurTheme : public QObject
{
    Q_OBJECT

public:
    explicit NotificateurTheme(QObject *parent = nullptr) : QObject(parent) {}

    // Methode publique : `emit` n'est autorise que dans la classe qui declare le signal.
    void annoncer() { emit theme_change(); }

signals:
    // Emis une fois par appel a Theme::appliquer(). Aucun widget n'est oblige de l'ecouter :
    // la feuille de style, elle, repolit tout le monde sans lui.
    void theme_change();
};

namespace Theme
{
// --- Le mode du produit (sprint 01) ----------------------------------------
// Deux jeux de couleurs, un seul actif a la fois. `Clair` est le mode par defaut :
// `main.cpp` l'applique explicitement au demarrage, et rien ne change tant que
// personne n'appelle `appliquer(Mode::Sombre)` (ce sera BO-4).
enum class Mode
{
    Clair,
    Sombre
};

// Le jeu de couleurs courant. Tout le reste du fichier le lit : aucun accesseur ne
// contient plus une teinte.
const Palette &palette_courante();
Mode mode_courant();

// Applique un mode a TOUTE l'application : police, palette Qt, feuille de style, puis
// emission de `theme_change()`. Sans effet visible en clair tant que les valeurs de
// `Palette::claire()` sont celles du produit (c'est le critere de non-regression du sprint).
void appliquer(Mode mode);

// La QPalette Qt correspondant a une palette du produit. La feuille de style ne couvre
// pas tout (menus natifs, infobulles, placeholders, quelques parties de QSpinBox) : sans
// elle, le mode sombre laisserait des ilots blancs.
QPalette palette_qt(const Palette &palette);

// La police unique du produit, posee sur QApplication par appliquer(). C'est elle que
// lisent les QFont() implicites : titres de graphiques, modeles, QPainter.
QFont police_produit();

// L'objet qui porte le signal `theme_change()` (voir NotificateurTheme ci-dessus). Tout
// element dessine au code (icones, graphiques, dock) s'y connecte pour se redessiner :
//     connect(Theme::notificateur(), &NotificateurTheme::theme_change,
//             this, &MaClasse::se_redessiner);
// La connexion typée remplace SIGNAL()/SLOT() partout depuis le sprint 06 : une faute de
// nom ne compile plus, au lieu de ne rien connecter en silence. Le retour est le type
// exact du porteur (et non QObject*) : c'est ce que demande connect() en syntaxe pointeur
// de fonction, et cela interdit de connecter autre chose que lui.
NotificateurTheme *notificateur();

// Palette. Les noms disent l'usage, pas la couleur : le jour ou l'accent passe du violet au
// vert, aucun appelant ne change.
QString fondApplication();
QString fondSurface();
QString fondLaterale();
QString textePrincipal();
// Texte secondaire : voir la mesure de contraste dans theme.cpp (critere 5).
QString texteSecondaire();
QString texteSurLaterale();
// Texte pose sur un fond plein (accent, negatif) : blanc, et c est un ROLE.
QString texteSurFondPlein();
QString accent();
// L'accent employe comme TEXTE (et non comme remplissage) : plus clair que `accent()`
// en mode sombre, ou une teinte assez foncee pour porter du blanc ne se lit pas sur
// une surface sombre. En clair, les deux renvoient la meme valeur.
QString accentTexte();
QString accentClair();
// Fond d'une LIGNE selectionnee (tableau). Distinct de accentClair : dans un tableau
// sans grille, un fond tres pale ne se voit pas (constat du 03/12 sur la page Transactions).
QString selection();
QString positif();
QString negatif();
QString negatifPlein();   // fond plein (bouton danger) : autre role, autre contraste
QString bordure();
// Bordure des ELEMENTS INTERACTIFS (champ de saisie, liste deroulante, bouton a cocher).
// Distincte de `bordure()` pour une raison mesuree (lot U-6, critere 5 du chantier M8-U) :
// la bordure decorative des cartes donne 1,15:1 sur le fond de l'application — parfait pour
// une separation discrete, insuffisant pour delimiter un champ que l'oeil doit trouver. Le
// repere WCAG 1.4.11 demande 3:1 pour cette information-la : cette teinte donne 3,64:1 sur
// blanc et 3,37:1 sur le fond de l'application.
QString bordureInteraction();
QString accentSurvol();
QString fondLateraleSurvol();
QString texteSurLateraleFaible();
QString texteSurLateraleEteint();
// Ajoutee par le lot U-4 : la seule couleur d'avertissement du produit.
QString avertissement();
// Ajoutee le 08/12/2026 (FIX_DOCK-02) : la couleur de l'INDICATEUR d'alerte, c'est-a-dire la
// pastille pleine posee sur une tuile du dock. A ne pas confondre avec la palette des
// categories (palette_categories.h) : les categories sont creees par l'utilisateur et portent
// SA couleur ; une alerte est un etat du produit et ne lui emprunte jamais la sienne, meme
// quand les deux valeurs coincident aujourd'hui.
QString alerte();
// Peinture du dock (voir Palette) : quatre teintes, jamais ecrites dans dock.cpp.
QString ombre();
QString reflet();
QString tuileHaut();
QString tuileBas();

// Les teintes de l'interrupteur clair / sombre (correctif 11). Elles ne dependent PAS du
// mode courant : ce sont celles du composant de JkHuger, et la piste doit rester la meme
// dans les deux modes. Voir TeintesInterrupteur dans palette.h.
const TeintesInterrupteur &interrupteur();

// Feuille de style unique de l'application (QSS). Elle est volontairement lisible et
// commentee : un correcteur doit pouvoir suivre chaque regle.
QString feuille_de_style();

// Donne a un widget une variante de style, construite a partir de la palette ci-dessus :
//    boutonPrincipal | boutonDanger | soldeTotal | etiquetteSecondaire | etiquetteErreur
// Pourquoi une feuille portee par le widget et non un selecteur d'identifiant : renommer un
// objet apres coup (ce que fait uic) n'est pas repris de facon fiable par Qt pour les
// feuilles posees sur QApplication. Mesure : le bouton restait blanc malgre un
// unpolish/polish. La feuille du widget, elle, s'applique toujours — et les couleurs
// restent definies ici, une seule fois.
void appliquer_variante(QWidget *widget, const QString &variante);
}

#endif // THEME_H
