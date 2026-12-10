#include "dialogue_import_csv.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QEventLoop>
#include <QFile>
#include <QFileDialog>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProgressDialog>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

#include "bonus/import_csv/importateur_csv.h"
#include "core/contexte_application.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "core/services/service_transaction.h"

namespace
{
QString texte_apercu(const ImportCsv::ApercuImport &apercu)
{
    QString texte = QObject::tr("Fichier : %1 enregistrement(s) ; %2 valide(s) ; %3 rejeté(s).\n")
                        .arg(apercu.nombre_enregistrements)
                        .arg(apercu.valides.size()).arg(apercu.rejets.size());
    if (apercu.doublons_potentiels > 0) {
        texte += QObject::tr("Correspondances exactes potentielles : %1.\n")
                     .arg(apercu.doublons_potentiels);
    }
    texte += QObject::tr("Les étiquettes et données absentes du CSV ne sont pas importées.\n\nAperçu (20 premières lignes au maximum) :\n");
    int vi = 0;
    int ri = 0;
    const int total = qMin(20, apercu.nombre_enregistrements);
    for (int i = 0; i < total; ++i) {
        if (vi < apercu.valides.size() && apercu.valides.at(vi).numero == i + 2) {
            const ImportCsv::LigneImport &ligne = apercu.valides.at(vi++);
            texte += QObject::tr("Ligne %1 — valide : %2, %3 FCFA, %4\n")
                         .arg(ligne.numero).arg(ligne.transaction.description.isEmpty()
                                                      ? QObject::tr("sans description")
                                                      : ligne.transaction.description)
                         .arg(ligne.transaction.montant)
                         .arg(ligne.transaction.date_operation.toString(Qt::ISODate));
        } else if (ri < apercu.rejets.size() && apercu.rejets.at(ri).numero == i + 2) {
            const ImportCsv::RejetImport &rejet = apercu.rejets.at(ri++);
            texte += QObject::tr("Ligne %1 — rejetée : %2\n")
                         .arg(rejet.numero).arg(rejet.motif);
        }
    }
    if (apercu.rejets.size() > ri) {
        texte += QObject::tr("\n%1 rejet(s) supplémentaire(s) : rapport détaillé consultable séparément.")
                     .arg(apercu.rejets.size() - ri);
    }
    return texte;
}
}

void DialogueImportCsv::executer(const ContexteApplication &contexte, QWidget *parent)
{
    if (contexte.transactions == nullptr || contexte.comptes == nullptr || contexte.categories == nullptr) {
        QMessageBox::warning(parent, QObject::tr("Import CSV indisponible"),
                             QObject::tr("Les services requis ne sont pas disponibles."));
        return;
    }

    QFileDialog selection(parent, QObject::tr("Importer des transactions CSV"), QString(),
                          QObject::tr("Fichiers CSV (*.csv);;Tous les fichiers (*)"));
    selection.setOption(QFileDialog::DontUseNativeDialog, true);
    selection.setFileMode(QFileDialog::ExistingFile);
    if (selection.exec() != QDialog::Accepted || selection.selectedFiles().isEmpty()) {
        return;
    }
    QFile fichier(selection.selectedFiles().first());
    if (!fichier.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(parent, QObject::tr("Lecture impossible"), fichier.errorString());
        return;
    }
    const QByteArray octets = fichier.readAll();
    if (fichier.error() != QFile::NoError) {
        QMessageBox::warning(parent, QObject::tr("Lecture impossible"), fichier.errorString());
        return;
    }

    ImportCsv::ImportateurCsv importateur(contexte.transactions, contexte.comptes,
                                           contexte.categories);
    const ImportCsv::ApercuImport apercu = importateur.previsualiser(octets);
    if (!apercu.erreur_fatale.isEmpty()) {
        QMessageBox::warning(parent, QObject::tr("CSV non valide"), apercu.erreur_fatale);
        return;
    }
    QDialog apercu_dialogue(parent);
    apercu_dialogue.setWindowTitle(apercu.peut_importer()
                                       ? QObject::tr("Vérifier l'import CSV")
                                       : QObject::tr("Aucune ligne importable"));
    apercu_dialogue.setMinimumSize(620, 430);
    auto *layout = new QVBoxLayout(&apercu_dialogue);
    auto *rapport = new QPlainTextEdit(&apercu_dialogue);
    rapport->setReadOnly(true);
    rapport->setPlainText(texte_apercu(apercu));
    layout->addWidget(rapport);
    if (!apercu.rejets.isEmpty()) {
        auto *rapport_complet = new QPushButton(QObject::tr("Consulter / enregistrer le rapport des rejets…"),
                                                &apercu_dialogue);
        layout->addWidget(rapport_complet);
        QObject::connect(rapport_complet, &QPushButton::clicked, &apercu_dialogue, [&]() {
            QString texte_rapport = QObject::tr("Rapport des rejets CSV\n\n");
            for (const ImportCsv::RejetImport &rejet : apercu.rejets) {
                texte_rapport += QObject::tr("Ligne %1 : %2\n").arg(rejet.numero).arg(rejet.motif);
            }
            QDialog rapport_dialogue(&apercu_dialogue);
            rapport_dialogue.setWindowTitle(QObject::tr("Rapport complet des rejets"));
            rapport_dialogue.resize(680, 480);
            auto *rapport_layout = new QVBoxLayout(&rapport_dialogue);
            auto *details = new QPlainTextEdit(&rapport_dialogue);
            details->setReadOnly(true);
            details->setPlainText(texte_rapport);
            rapport_layout->addWidget(details);
            auto *actions = new QDialogButtonBox(QDialogButtonBox::Close, &rapport_dialogue);
            auto *enregistrer = actions->addButton(QObject::tr("Enregistrer le rapport…"),
                                                   QDialogButtonBox::ActionRole);
            QObject::connect(enregistrer, &QPushButton::clicked, &rapport_dialogue, [&]() {
                const QString chemin = QFileDialog::getSaveFileName(
                    &rapport_dialogue, QObject::tr("Enregistrer le rapport des rejets"),
                    QStringLiteral("rapport_rejets.txt"), QObject::tr("Fichier texte (*.txt)"));
                if (chemin.isEmpty()) return;
                QFile sortie(chemin);
                if (!sortie.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                    QMessageBox::warning(&rapport_dialogue, QObject::tr("Enregistrement impossible"),
                                         sortie.errorString());
                    return;
                }
                sortie.write(texte_rapport.toUtf8());
                sortie.close();
            });
            QObject::connect(actions, &QDialogButtonBox::rejected,
                             &rapport_dialogue, &QDialog::reject);
            rapport_layout->addWidget(actions);
            rapport_dialogue.exec();
        });
    }
    auto *boutons = new QDialogButtonBox(QDialogButtonBox::Cancel, &apercu_dialogue);
    auto *importer = boutons->addButton(QObject::tr("Continuer"), QDialogButtonBox::AcceptRole);
    importer->setEnabled(apercu.peut_importer());
    QObject::connect(boutons, &QDialogButtonBox::rejected, &apercu_dialogue, &QDialog::reject);
    QObject::connect(importer, &QPushButton::clicked, &apercu_dialogue, &QDialog::accept);
    layout->addWidget(boutons);
    if (apercu_dialogue.exec() != QDialog::Accepted) {
        return;
    }

    ImportCsv::PolitiqueDoublons politique = ImportCsv::PolitiqueDoublons::conserver;
    if (apercu.doublons_potentiels > 0) {
        QMessageBox choix(parent);
        choix.setIcon(QMessageBox::Warning);
        choix.setWindowTitle(QObject::tr("Correspondances exactes possibles"));
        choix.setText(QObject::tr("%1 correspondance(s) exacte(s) potentielle(s) détectée(s).")
                          .arg(apercu.doublons_potentiels));
        choix.setInformativeText(QObject::tr("Voulez-vous conserver toutes les lignes, y compris les doublons, ou ignorer les correspondances exactes ?"));
        QPushButton *conserver = choix.addButton(QObject::tr("Conserver toutes les lignes"), QMessageBox::AcceptRole);
        QPushButton *ignorer = choix.addButton(QObject::tr("Ignorer les correspondances"), QMessageBox::DestructiveRole);
        choix.addButton(QMessageBox::Cancel);
        choix.exec();
        if (choix.clickedButton() == ignorer) {
            politique = ImportCsv::PolitiqueDoublons::ignorer_correspondances_exactes;
        } else if (choix.clickedButton() != conserver) {
            return;
        }
    }

    const Resultat depart = importateur.commencer_import(apercu, politique);
    if (!depart.est_succes()) {
        QMessageBox::warning(parent, QObject::tr("Import impossible"), depart.message());
        return;
    }
    const int doublons_ignores = qMax(0, apercu.valides.size() - static_cast<int>(depart.id_cree()));
    // commencer_import peut retourner succès sans lot si toutes les lignes ont été ignorées.
    // La transaction métier expose son état actif ; aucun processEvents() ni écriture parallèle.
    if (!contexte.transactions->import_lot_actif()) {
        QMessageBox::information(parent, QObject::tr("Import terminé"),
                                 QObject::tr("Aucune nouvelle transaction : %1 correspondance(s) exacte(s) ont été ignorées.")
                                     .arg(doublons_ignores));
        return;
    }

    const int nombre_a_importer = static_cast<int>(depart.id_cree());
    QProgressDialog progression(QObject::tr("Import des transactions…"), QObject::tr("Annuler"),
                                0, nombre_a_importer, parent);
    progression.setWindowTitle(QObject::tr("Import CSV"));
    progression.setWindowModality(Qt::WindowModal);
    progression.setMinimumDuration(0);
    progression.setValue(0);
    QEventLoop boucle;
    QTimer minuterie;
    minuterie.setInterval(0);
    int progression_courante = 0;
    Resultat resultat = Resultat::ok();
    bool annule = false;
    QObject::connect(&progression, &QProgressDialog::canceled, &boucle, [&]() {
        annule = true;
        minuterie.stop();
        resultat = importateur.annuler_import();
        boucle.quit();
    });
    QObject::connect(&minuterie, &QTimer::timeout, &boucle, [&]() {
        bool termine = false;
        resultat = importateur.continuer_import(500, &termine);
        if (!resultat.est_succes()) {
            minuterie.stop();
            boucle.quit();
            return;
        }
        progression_courante = qMin(nombre_a_importer, static_cast<int>(resultat.id_cree()));
        progression.setValue(progression_courante);
        if (termine) {
            minuterie.stop();
            boucle.quit();
        }
    });
    progression.show();
    minuterie.start();
    boucle.exec();
    progression.close();

    if (annule) {
        QMessageBox::information(parent, QObject::tr("Import annulé"),
                                 resultat.est_succes()
                                     ? QObject::tr("L'import a été annulé ; aucune transaction du lot n'a été conservée.")
                                     : resultat.message());
    } else if (resultat.est_succes()) {
        QMessageBox::information(parent, QObject::tr("Import terminé"),
                                 QObject::tr("%1 transaction(s) ajoutée(s). %2 ligne(s) rejetée(s). %3 correspondance(s) ignorée(s).\n\nLes étiquettes ne figurent pas dans le CSV et ne sont pas importées.")
                                     .arg(resultat.id_cree()).arg(apercu.rejets.size())
                                     .arg(doublons_ignores));
    } else {
        QMessageBox::warning(parent, QObject::tr("Import annulé"), resultat.message());
    }
}
