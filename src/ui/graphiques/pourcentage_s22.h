#ifndef POURCENTAGE_S22_H
#define POURCENTAGE_S22_H
#include <QtGlobal>
// Centiemes de pour cent, arrondis au plus proche, sans multiplication qint64.
// Retourne -1 pour valeurs invalides. Exemple 1/3 -> 3333, affiche 33,33 %.
inline int pourcentage_centiemes(qint64 valeur, qint64 total)
{
    if (valeur < 0 || total <= 0 || valeur > total) return -1;
    if (valeur == total) return 10000;
    qint64 reste = valeur;
    int resultat = 0;
    for (int chiffre = 0; chiffre < 5; ++chiffre) {
        qint64 accumule = 0; int quotient = 0;
        for (int i = 0; i < 10; ++i) {
            if (accumule >= total - reste) { accumule -= total - reste; ++quotient; }
            else accumule += reste;
        }
        reste = accumule;
        if (chiffre < 4) resultat = resultat * 10 + quotient;
        else if (quotient >= 5) ++resultat;
    }
    return resultat;
}
#endif
