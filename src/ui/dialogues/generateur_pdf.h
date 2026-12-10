#ifndef GENERATEUR_PDF_H
#define GENERATEUR_PDF_H

#include <QImage>
#include <QString>
#include "core/services/service_rapport.h"

class GenerateurPdf
{
public:
    static bool disponible();
    static QString extension();
    static QString filtre_fichier();
    static QString type_sortie();

    // Écrit atomiquement un PDF ou, si PrintSupport n’est pas dans le kit, un HTML autonome.
    static bool generer(const DonneesRapport &donnees, const QImage &graphique,
                        const QString &chemin, QString *erreur = nullptr);
};

#endif // GENERATEUR_PDF_H
