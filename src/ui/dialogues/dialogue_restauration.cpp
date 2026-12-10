#include "dialogue_restauration.h"

#include <QCheckBox>
#include <QDateTime>
#include <QDialog>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QPushButton>

#include "core/services/service_restauration.h"

void DialogueRestauration::executer(ServiceRestauration *service, QWidget *parent)
{
    if (service == nullptr) {
        QMessageBox::warning(parent, QObject::tr("Restauration indisponible"),
                             QObject::tr("Le service de restauration n'est pas disponible."));
        return;
    }
    QFileDialog choix(parent, QObject::tr("Choisir une sauvegarde à restaurer"), QString(),
                      QObject::tr("Sauvegardes SQLite (*.db *.sqlite *.sqlite3)"));
    choix.setOption(QFileDialog::DontUseNativeDialog, true);
    choix.setFileMode(QFileDialog::ExistingFile);
    if (choix.exec() != QDialog::Accepted || choix.selectedFiles().isEmpty()) {
        return;
    }

    const QString chemin = choix.selectedFiles().first();
    const CopieSauvegarde copie = service->inspecter(chemin);
    if (!copie.compatible) {
        QMessageBox::warning(parent, QObject::tr("Sauvegarde non restaurable"),
                             copie.motif_refus.isEmpty()
                                 ? QObject::tr("La copie n'est pas compatible.")
                                 : copie.motif_refus);
        return;
    }

    QMessageBox confirmation(parent);
    confirmation.setIcon(QMessageBox::Warning);
    confirmation.setWindowTitle(QObject::tr("Confirmer la restauration"));
    confirmation.setText(QObject::tr("La base actuelle sera remplacée par cette sauvegarde :\n%1")
                              .arg(QFileInfo(chemin).absoluteFilePath()));
    confirmation.setInformativeText(
        QObject::tr("Copie SQLite compatible, intégrité vérifiée. Schéma v%1; taille %2 octet(s); "
                    "date de modification du fichier : %3. Cette date est une métadonnée de fichier, "
                    "pas une preuve de la date de création du snapshot. Une copie de sécurité de la "
                    "base actuelle sera créée et vérifiée avant remplacement. Cette action ne peut "
                    "pas être annulée depuis l'application.")
            .arg(copie.version_schema).arg(copie.taille)
            .arg(copie.modification.toString(Qt::ISODate)));
    QCheckBox *date_risque = nullptr;
    // La protection temporelle est vérifiée par le service, au dernier moment. Si elle refuse,
    // la personne doit repasser par une confirmation distincte et explicite.
    confirmation.setStandardButtons(QMessageBox::Cancel);
    QPushButton *restaurer = confirmation.addButton(
        QObject::tr("Restaurer cette sauvegarde"), QMessageBox::AcceptRole);
    confirmation.setDefaultButton(QMessageBox::Cancel);
    confirmation.exec();
    if (confirmation.clickedButton() != restaurer) {
        return;
    }

    Resultat resultat = service->restaurer(chemin, false);
    if (!resultat.est_succes()
        && (resultat.message().contains(QObject::tr("plus récente"), Qt::CaseInsensitive)
            || resultat.message().contains(QObject::tr("date"), Qt::CaseInsensitive))) {
        QMessageBox avertissement(parent);
        avertissement.setIcon(QMessageBox::Warning);
        avertissement.setWindowTitle(QObject::tr("Date de sauvegarde à vérifier"));
        avertissement.setText(resultat.message());
        avertissement.setInformativeText(QObject::tr("Vous pouvez continuer uniquement si vous comprenez que cette sauvegarde peut remplacer des données plus récentes."));
        date_risque = new QCheckBox(QObject::tr("Je comprends le risque et veux continuer"));
        avertissement.setCheckBox(date_risque);
        avertissement.setStandardButtons(QMessageBox::Cancel | QMessageBox::Yes);
        avertissement.button(QMessageBox::Yes)->setText(QObject::tr("Continuer la restauration"));
        avertissement.setDefaultButton(QMessageBox::Cancel);
        avertissement.exec();
        const bool autorise = avertissement.clickedButton() == avertissement.button(QMessageBox::Yes)
                              && date_risque->isChecked();
        if (!autorise) {
            return;
        }
        resultat = service->restaurer(chemin, true);
    }

    if (resultat.est_succes()) {
        QMessageBox::information(
            parent, QObject::tr("Restauration terminée"),
            QObject::tr("La sauvegarde a été restaurée.\n\nCopie de sécurité créée et vérifiée :\n%1")
                .arg(service->derniere_copie_securite()));
    } else {
        QMessageBox::critical(parent, QObject::tr("Restauration échouée"), resultat.message());
    }
}
