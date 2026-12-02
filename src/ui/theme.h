// ----------------------------------------------------------------------------
// theme.h
// Role : l'unique endroit ou vivent les couleurs et la feuille de style de l'application.
// Module : UI (assemblage M8)   Date : 02/12/2026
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
inline QString fondApplication()   { return QStringLiteral("#f4f6fb"); }
inline QString fondSurface()       { return QStringLiteral("#ffffff"); }
inline QString fondLaterale()      { return QStringLiteral("#151a23"); }
inline QString textePrincipal()    { return QStringLiteral("#111827"); }
inline QString texteSecondaire()   { return QStringLiteral("#6b7280"); }
inline QString texteSurLaterale()  { return QStringLiteral("#e5e7eb"); }
inline QString accent()            { return QStringLiteral("#4f46e5"); }
inline QString accentClair()       { return QStringLiteral("#eef2ff"); }
inline QString positif()           { return QStringLiteral("#047857"); }
inline QString negatif()           { return QStringLiteral("#b91c1c"); }
inline QString bordure()           { return QStringLiteral("#e5e7eb"); }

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
