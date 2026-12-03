#include <QApplication>
#include "ui/fenetre_principale.h"
#include "ui/theme.h"

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);

    // Ces deux noms doivent etre fixes AVANT toute ouverture de base : Qt s'en sert pour
    // choisir le dossier de donnees (QStandardPaths). Sans eux, ce dossier porte le nom
    // de l'executable, qui change d'une machine a l'autre.
    QCoreApplication::setOrganizationName(QStringLiteral("IFRI-G16"));
    QCoreApplication::setApplicationName(QStringLiteral("Cashflood"));

    // Une seule feuille de style pour toute l'application (src/ui/theme.cpp) : aucune
    // fenetre ne definit de couleur elle-meme.
    application.setStyleSheet(Theme::feuille_de_style());

    FenetrePrincipale fenetre;
    fenetre.show();

    return application.exec();
}
