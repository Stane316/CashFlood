#ifndef VARIATION_PERIODE_H
#define VARIATION_PERIODE_H

#include <QString>
#include <QtGlobal>

// Variation lisible commune aux écrans et au rapport. Vide si la valeur précédente
// est nulle ou négative : aucun pourcentage trompeur n'est alors produit.
QString texte_variation_periode(qint64 courant, qint64 precedent);

#endif // VARIATION_PERIODE_H
