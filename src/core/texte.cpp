// ----------------------------------------------------------------------------
// texte.cpp
// Role : implementation de texte.h (voir l'en-tete pour la regle et sa raison).
// Module : socle (outil partage)   Decision : Stane, 02/12/2026
// ----------------------------------------------------------------------------
#include "texte.h"

#include <QChar>

namespace
{
// Lettres que la decomposition Unicode ne separe PAS en « lettre + accent », et qui doivent
// pourtant se comparer comme leur equivalent. Peu nombreuses, mais visibles : « Cœur » et
// « Coeur » sont le meme nom pour un utilisateur.
QString developper_ligatures(const QString &texte)
{
    QString resultat;
    resultat.reserve(texte.size());
    for (const QChar caractere : texte)
    {
        switch (caractere.unicode())
        {
        case 0x0153:                        // œ
        case 0x0152:                        // Œ
            resultat += QStringLiteral("oe");
            break;
        case 0x00E6:                        // æ
        case 0x00C6:                        // Æ
            resultat += QStringLiteral("ae");
            break;
        case 0x00DF:                        // ß
            resultat += QStringLiteral("ss");
            break;
        default:
            resultat += caractere;
            break;
        }
    }
    return resultat;
}
}

QString Texte::sans_casse_ni_accents(const QString &texte)
{
    // 1. Ligatures : elles n'ont pas de decomposition.
    const QString developpe = developper_ligatures(texte);

    // 2. Decomposition canonique : « é » devient « e » suivi d'un accent combinant.
    const QString decompose = developpe.normalized(QString::NormalizationForm_D);

    // 3. Retrait des marques (accents, cedilles, tremas) : c'est la qu'un accent disparait.
    QString sans_marques;
    sans_marques.reserve(decompose.size());
    for (const QChar caractere : decompose)
    {
        if (caractere.category() != QChar::Mark_NonSpacing)
            sans_marques += caractere;
    }

    // 4. Repli de la casse. toCaseFolded() (et non toLower()) : c'est la forme prevue pour
    //    les comparaisons, elle traite aussi les alphabets non latins.
    return sans_marques.toCaseFolded();
}

bool Texte::egales_sans_casse_ni_accents(const QString &un, const QString &autre)
{
    return sans_casse_ni_accents(un) == sans_casse_ni_accents(autre);
}
