// ----------------------------------------------------------------------------
// formatage_montant.cpp
// Rôle    : mise en forme et lecture des montants en FCFA (RT-02).
// Module  : M2 (comptes), étape U0 — outil partagé par tout le projet.
// Auteur  : Stane (tâche reprise à Flavia, décision D14 du 01/12/2026)   Date : 01/12/2026
// ----------------------------------------------------------------------------
#include "formatage_montant.h"

namespace {

// Espace insécable : le séparateur que NOUS produisons (jamais celui de QLocale).
const QChar ESPACE_INSECABLE(0x00A0);

// Espace fine insécable : ce que QLocale produit avec Qt 5.15. On l'accepte à la lecture, car
// un montant copié depuis un affichage ou un texte peut la contenir.
const QChar ESPACE_FINE_INSECABLE(0x202F);

const QString SUFFIXE_FCFA = QStringLiteral(" FCFA");
const QString CODE_FCFA = QStringLiteral("FCFA");

// Groupe les chiffres par trois depuis la droite : « 1234567 » -> « 1 234 567 ».
QString grouper_les_milliers(const QString &chiffres)
{
    QString resultat = chiffres;
    for (int position = resultat.size() - 3; position > 0; position -= 3)
        resultat.insert(position, ESPACE_INSECABLE);
    return resultat;
}

}   // namespace

QString formater_montant(qint64 montant)
{
    // Le signe est traité à part, sur une valeur non signée : la valeur absolue du plus petit
    // entier négatif (-9 223 372 036 854 775 808) n'existe pas en qint64 et un qAbs() dessus
    // serait un comportement indéfini. Ce détour, lui, est exact.
    const bool negatif = montant < 0;
    const quint64 valeur = negatif ? (~static_cast<quint64>(montant) + 1U)
                                   : static_cast<quint64>(montant);

    const QString chiffres = grouper_les_milliers(QString::number(valeur));
    return (negatif ? QStringLiteral("-") : QString()) + chiffres + SUFFIXE_FCFA;
}

qint64 lire_montant(const QString &texte, bool *lisible)
{
    if (lisible != nullptr)
        *lisible = false;

    // 1. Les séparateurs de toute sorte disparaissent : ils ne portent aucune information.
    QString propre = texte.trimmed();
    propre.remove(ESPACE_INSECABLE);
    propre.remove(ESPACE_FINE_INSECABLE);
    propre.remove(QLatin1Char(' '));

    // 2. Le suffixe « FCFA » est facultatif et insensible à la casse
    //    (« 1 000 FCFA » comme « 1 000 fcfa »).
    if (propre.endsWith(CODE_FCFA, Qt::CaseInsensitive))
        propre.chop(CODE_FCFA.size());

    // 3. Il ne doit rester qu'un entier. Une chaîne vide, une virgule, un point ou un exposant
    //    laissent toLongLong() en échec : c'est exactement le comportement voulu. Un nombre trop
    //    grand pour un qint64 le met aussi en échec (débordement détecté par Qt).
    if (propre.isEmpty())
        return 0;

    bool convertible = false;
    const qint64 valeur = propre.toLongLong(&convertible);
    if (lisible != nullptr)
        *lisible = convertible;
    return convertible ? valeur : 0;
}
