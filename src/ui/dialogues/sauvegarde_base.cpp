// ----------------------------------------------------------------------------
// sauvegarde_base.cpp
// Role : implementation de sauvegarde_base.h.
// Module : M7 (reinitialisation et sauvegarde), etage U   Auteur : Stane   Date : 05/12/2026
// ----------------------------------------------------------------------------
#include "sauvegarde_base.h"

#include <QCoreApplication>
#include <QDate>
#include <QDir>
#include <QFileDialog>
#include <QStandardPaths>
#include <QWidget>

#include "core/services/service_donnees.h"
#include "ui/composants.h"

namespace SauvegardeBase
{
QString choisir_destination(QWidget *parent, const ServiceDonnees *service)
{
    // Le dossier « Documents » de l'utilisateur : un endroit qu'il retrouve, et pas le dossier de
    // l'application, qui peut etre efface en meme temps qu'elle.
    const QString dossier = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString proposition =
        QDir(dossier).filePath(service->nom_sauvegarde_propose(QDate::currentDate()));

    return QFileDialog::getSaveFileName(
        parent, QCoreApplication::translate("SauvegardeBase", "Sauvegarder la base"),
        proposition,
        QCoreApplication::translate("SauvegardeBase", "Base Ca$hfl00d (*.db)"));
}

void sauvegarder_avec_dialogue(ServiceDonnees *service, QWidget *parent)
{
    const QString destination = choisir_destination(parent, service);
    if (destination.isEmpty()) {
        return; // l'utilisateur a annule : ce n'est pas une erreur, on ne dit rien
    }

    const Resultat resultat = service->sauvegarder(destination);

    // C10 : boite du produit, en francais et habillee — jamais une QMessageBox nue, qui
    // afficherait « OK » et prendrait l'apparence du systeme (constat M8-6).
    if (resultat.est_succes()) {
        Composants::informer(parent,
                             QCoreApplication::translate("SauvegardeBase", "Sauvegarde"),
                             QCoreApplication::translate("SauvegardeBase",
                                                         "Sauvegarde enregistrée :\n%1")
                                 .arg(QDir::toNativeSeparators(destination)));
        return;
    }

    Composants::informer(parent,
                         QCoreApplication::translate("SauvegardeBase", "Sauvegarde impossible"),
                         resultat.message());
}
} // namespace SauvegardeBase
