// ----------------------------------------------------------------------------
// texte.h
// Role : comparer des noms comme les compare un etre humain francophone.
// Module : socle (outil partage)   Decision : Stane, 02/12/2026
// Auteur  : Stane            Date : 02/12/2026
// Remarque : une seule regle pour tout le projet. Tout endroit qui compare deux noms
//            (comptes, categories, et demain la recherche de M6) passe par ici : sinon
//            deux regles differentes coexistent et l'utilisateur voit un doublon
//            apparaitre la ou il n'y en a pas.
// ----------------------------------------------------------------------------
#ifndef TEXTE_H
#define TEXTE_H

#include <QString>

namespace Texte
{
// « Éducation », « education » et « ÉDUCATION » donnent le meme resultat.
// Les accents sont retires par decomposition Unicode (pas par une table ecrite a la main,
// qui oublierait toujours un cas), puis la casse est repliee.
QString sans_casse_ni_accents(const QString &texte);

// Vrai si les deux textes designent le meme mot, a la casse et aux accents pres.
bool egales_sans_casse_ni_accents(const QString &un, const QString &autre);
}

#endif // TEXTE_H
