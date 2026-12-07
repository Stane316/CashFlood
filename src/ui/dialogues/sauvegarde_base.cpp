// ----------------------------------------------------------------------------
// sauvegarde_base.cpp
// Role : implementation de sauvegarde_base.h.
// Module : M7 (reinitialisation et sauvegarde), etage U   Auteur : Stane   Date : 05/12/2026
// ----------------------------------------------------------------------------
#include "sauvegarde_base.h"

#include <QCoreApplication>
#include <QDate>
#include <QDir>

#include <QDialog>
#include <QFileDialog>
#include <QStringList>
#include <QStandardPaths>
#include <QWidget>

#include "core/services/service_donnees.h"
#include "ui/composants.h"

namespace SauvegardeBase
{
QString choisir_destination(QWidget *parent, const ServiceDonnees *service)
{
    // Le dossier « Documents » de l'utilisateur : un endroit qu'il retrouve, et pas le dossier de
    // l'application, qui peut etre efface en meme temps qu'elle. Mais s'il n'existe pas — poste
    // sans dossier Documents, session de recette, machine de CI —, on propose le dossier
    // personnel, puis le dossier courant : le selecteur ne doit JAMAIS s'ouvrir sur un chemin
    // qui n'existe pas (mesure du 07/12 : le nom de fichier devenait un chemin complet colle
    // bout a bout, et la sauvegarde echouait).
    QString dossier = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (!QDir(dossier).exists()) {
        dossier = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    }
    if (!QDir(dossier).exists()) {
        dossier = QDir::currentPath();
    }
    const QString proposition = service->nom_sauvegarde_propose(QDate::currentDate());

    // R-09 (recette M8) : le selecteur etait celui du SYSTEME. Il en resultait trois choses :
    // il ne se pilotait pas (la recette ne pouvait pas ecrire de fichier, donc R-09 restait en
    // FAIL), il changeait d'apparence d'un poste a l'autre, et il pouvait refuser un nom de
    // fichier que Qt, lui, accepte. Le selecteur Qt (DontUseNativeDialog) est le meme sur
    // Windows, Linux et macOS, il se pilote, et il reste en francais.
    QFileDialog dialogue(parent, QCoreApplication::translate("SauvegardeBase",
                                                             "Sauvegarder la base"),
                         proposition,
                         QCoreApplication::translate("SauvegardeBase",
                                                     "Base Ca$hfl00d (*.db)"));
    dialogue.setOption(QFileDialog::DontUseNativeDialog, true);
    dialogue.setAcceptMode(QFileDialog::AcceptSave);
    dialogue.setFileMode(QFileDialog::AnyFile);
    dialogue.setDefaultSuffix(QStringLiteral("db"));
    // Le dossier d'un cote, le NOM de l'autre : passer un chemin complet a selectFile() laissait
    // le nom precedemment propose se coller derriere le dossier choisi.
    dialogue.setDirectory(dossier);
    dialogue.selectFile(proposition);
    if (dialogue.exec() != QDialog::Accepted) {
        return QString(); // annulation : ce n'est pas une erreur, on ne dit rien
    }
    const QStringList choisis = dialogue.selectedFiles();
    return choisis.isEmpty() ? QString() : choisis.first();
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
