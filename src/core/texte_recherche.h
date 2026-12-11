// ----------------------------------------------------------------------------
// texte_recherche.h
// Rôle : fournir les opérations de recherche textuelle utilisées par l'application.
// La comparaison est insensible aux accents et à la casse : « cafe » correspond à « Café »,
// « CAFE » et « cafe ». La normalisation est centralisée dans Texte afin que toutes les
// recherches appliquent la même règle. Ce composant n'a pas de dépendance vers la base ni
// vers l'interface et peut donc être testé séparément.
// ----------------------------------------------------------------------------
#ifndef TEXTE_RECHERCHE_H
#define TEXTE_RECHERCHE_H

#include <QString>
#include <QStringList>

// Forme comparable d'un texte : accents retires, tout en minuscules, ligatures developpees
// (oe, ae, ss), et espaces reduits a un seul, sans espace de debut ni de fin.
// A APPLIQUER AUX DEUX COTES d'une comparaison : le texte cherche ET le texte parcouru.
// D'un seul cote, « cafe » trouverait « cafe » mais pas « Café » (ou l'inverse).
QString normaliser_pour_recherche(const QString &texte);

// Les mots a trouver, deja normalises : "  Cafe  du " -> ("cafe", "du"). Liste vide si le
// texte ne contient que des espaces. Un mot n'a pas besoin d'etre entier : la recherche
// teste « contient », donc « caf » suffit a trouver « cafe ».
QStringList mots_de_recherche(const QString &texte);

#endif // TEXTE_RECHERCHE_H
