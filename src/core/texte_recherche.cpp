// ----------------------------------------------------------------------------
// texte_recherche.cpp
// Role : implementation de texte_recherche.h.
// Module : M6 (recherche)   Auteur : Stane   Date : 03/12/2026
// ----------------------------------------------------------------------------
#include "texte_recherche.h"

#include "core/texte.h"

QString normaliser_pour_recherche(const QString &texte)
{
    // Tout le travail difficile (decomposition Unicode, retrait des marques, ligatures
    // oe / ae / ss, repli de la casse) est fait par Texte::sans_casse_ni_accents() : c'est
    // la regle unique du projet, celle qui decide aussi qu'un nom de compte deja pris.
    //
    // La recherche demande une chose de plus, que la comparaison de noms n'a pas besoin de
    // connaitre : les ESPACES. «  Cafe   du  matin » et « Cafe du matin » doivent se
    // comporter pareil, sinon un utilisateur qui tape deux espaces ne trouve plus rien.
    // simplified() retire les espaces de debut et de fin et reduit toute suite d'espaces
    // (y compris tabulation et espace insecable) a un seul.
    return Texte::sans_casse_ni_accents(texte).simplified();
}

QStringList mots_de_recherche(const QString &texte)
{
    const QString normalise = normaliser_pour_recherche(texte);
    if (normalise.isEmpty()) {
        return QStringList();
    }

    // normaliser_pour_recherche() a deja reduit les espaces a un seul : le decoupage ne peut
    // donc produire aucun morceau vide. On evite ainsi l'option SkipEmptyParts, dont le nom
    // change entre Qt 5.12 (QString::SkipEmptyParts) et Qt 5.15 (Qt::SkipEmptyParts) — un
    // detail qui casserait la compilation sur l'une des deux machines du binome.
    return normalise.split(QLatin1Char(' '));
}
