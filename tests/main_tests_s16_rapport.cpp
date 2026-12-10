#include <QApplication>
#include <QtDebug>
#include "registre_tests.h"

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    if (RegistreTests::lanceurs().isEmpty()) {
        qCritical() << "Aucun test S16 enregistré.";
        return 1;
    }
    int echecs = 0;
    for (const RegistreTests::Lanceur &lanceur : RegistreTests::lanceurs())
        echecs += lanceur(argc, argv);
    return echecs;
}
