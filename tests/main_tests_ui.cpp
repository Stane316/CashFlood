// ----------------------------------------------------------------------------
// main_tests_ui.cpp
// Rôle    : le main() unique des tests d'INTERFACE qui utilisent le registre.
// Module  : socle des tests (BO-3, BO3-02)
// Auteur  : Stane            Date : 08/12/2026
// Remarque: main_tests.cpp crée un QCoreApplication, ce qui suffit au coeur mais interdit
//           QPixmap et QWidget. Les deux projets de tests d'interface déjà présents
//           (tests_ui, tests_dock) portent chacun un QTEST_MAIN et n'ont donc qu'une classe ;
//           celui-ci a deux classes (les pastilles et le modèle des catégories), d'où le
//           registre et ce main-là.
// ----------------------------------------------------------------------------
#include <QApplication>
#include <QtDebug>

#include "registre_tests.h"

int main(int argc, char *argv[])
{
    // Les tests d'interface ne dessinent rien : si personne n'a choisi de plateforme, on prend
    // « offscreen ». Sans cela, une machine sans écran (intégration continue, session ssh)
    // ferait échouer la création de QApplication avant le premier cas.
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
    }

    QApplication application(argc, argv);

    if (RegistreTests::lanceurs().isEmpty()) {
        // Un executable qui ne lance rien afficherait "0 echec" : on refuse ce faux succes.
        qCritical() << "Aucun test enregistre : verifier tests_pastilles.pro (relancer qmake).";
        return 1;
    }

    int nombre_echecs = 0;
    for (const RegistreTests::Lanceur &lanceur : RegistreTests::lanceurs()) {
        nombre_echecs += lanceur(argc, argv);
    }

    return nombre_echecs;
}
