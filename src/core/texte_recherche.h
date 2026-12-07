// ----------------------------------------------------------------------------
// texte_recherche.h
// Role : l'outil de la recherche par texte (M6, etape T1, exigence EX-R1 / PQ-1).
// Module : M6 (recherche)   Auteur : Stane   Date : 03/12/2026
// Remarque : "cafe" doit trouver "Café", "CAFE" et "cafe". La regle de comparaison
//            n'est PAS ecrite ici : elle l'est deja une seule fois, dans Texte::
//            (decision du 02/12, defaut M6-2 du registre). Ce fichier ajoute ce que la
//            recherche demande en plus, et rien d'autre. Une seconde normalisation
//            donnerait tot ou tard deux recherches qui ne trouvent pas la meme chose.
//            Aucune dependance vers la base ni vers l'interface : l'outil se teste seul.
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
