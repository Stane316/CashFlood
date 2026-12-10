#include "variation_periode.h"
#include <QObject>

QString texte_variation_periode(qint64 courant, qint64 precedent)
{
    if (precedent <= 0) return QString();
    const double pourcentage = 100.0 * static_cast<double>(courant - precedent)
                               / static_cast<double>(precedent);
    const int arrondi = static_cast<int>(pourcentage < 0 ? pourcentage - 0.5 : pourcentage + 0.5);
    if (arrondi == 0) return QObject::tr("identique à la période précédente");
    return arrondi > 0 ? QObject::tr("%1 % de plus que la période précédente").arg(arrondi)
                       : QObject::tr("%1 % de moins que la période précédente").arg(-arrondi);
}
