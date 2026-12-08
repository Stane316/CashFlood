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

#include <QString>

class QWidget;

namespace Theme
{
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
QString accentClair();
// Fond d'une LIGNE selectionnee (tableau). Distinct de accentClair : dans un tableau
// sans grille, un fond tres pale ne se voit pas (constat du 03/12 sur la page Transactions).
QString selection();
QString positif();
QString negatif();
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
