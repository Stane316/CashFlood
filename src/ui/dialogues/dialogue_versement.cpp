#include "dialogue_versement.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QVBoxLayout>

#include "core/formatage_montant.h"
#include "core/modele/filtre_transactions.h"
#include "core/services/service_epargne.h"
#include "core/services/service_transaction.h"
#include "ui/champs/champ_montant.h"
#include "ui/theme.h"

DialogueVersement::DialogueVersement(ServiceEpargne *service, ServiceTransaction *transactions,
                                     int objectif_id, const QString &nom_objectif, QWidget *parent)
    : QDialog(parent), m_service(service), m_transactions(transactions), m_objectif_id(objectif_id)
{
    setWindowTitle(tr("Ajouter un versement — %1").arg(nom_objectif));
    auto *racine = new QVBoxLayout(this);
    auto *formulaire = new QFormLayout;
    m_montant = new QLineEdit(this);
    m_montant->setPlaceholderText(tr("Ex. 25 000"));
    m_date = new QDateEdit(QDate::currentDate(), this);
    m_date->setCalendarPopup(true);
    m_date->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    m_note = new QLineEdit(this);
    m_note->setMaxLength(ServiceEpargne::NOTE_LONGUEUR_MAX);
    m_transaction = new QComboBox(this);
    charger_transactions();
    formulaire->addRow(tr("Montant (FCFA)"), m_montant);
    formulaire->addRow(tr("Date"), m_date);
    formulaire->addRow(tr("Note"), m_note);
    formulaire->addRow(tr("Transaction liée (facultatif)"), m_transaction);
    racine->addLayout(formulaire);
    auto *explication = new QLabel(tr("La transaction liée est une référence descriptive. "
                                      "Elle n'est ni modifiée ni vérifiée comme transfert."), this);
    explication->setWordWrap(true);
    racine->addWidget(explication);
    m_erreur = new QLabel(this);
    m_erreur->setWordWrap(true);
    Theme::appliquer_variante(m_erreur, QStringLiteral("etiquetteErreur"));
    m_erreur->hide();
    racine->addWidget(m_erreur);
    auto *boutons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    boutons->button(QDialogButtonBox::Save)->setText(tr("Enregistrer"));
    boutons->button(QDialogButtonBox::Cancel)->setText(tr("Annuler"));
    racine->addWidget(boutons);
    ChampMontant::installer(m_montant, m_erreur, false);
    connect(boutons, &QDialogButtonBox::accepted, this, &DialogueVersement::accept);
    connect(boutons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void DialogueVersement::charger_transactions()
{
    m_transaction->addItem(tr("Aucune"), 0);
    if (m_transactions == nullptr) return;
    const QList<Transaction> liste = m_transactions->rechercher(FiltreTransactions());
    const int limite = qMin(500, liste.size());
    for (int i = 0; i < limite; ++i) {
        const Transaction &t = liste.at(i);
        m_transaction->addItem(QStringLiteral("#%1 · %2 · %3 · %4")
                                   .arg(t.id).arg(t.date_operation.toString(Qt::ISODate))
                                   .arg(formater_montant(t.montant), t.description.left(50)),
                               t.id);
    }
}

void DialogueVersement::accept()
{
    bool lisible = false;
    const qint64 montant = lire_montant(m_montant->text(), &lisible);
    if (!lisible) {
        m_erreur->setText(tr("Saisissez un montant valide."));
        m_erreur->show();
        return;
    }
    if (m_service == nullptr) {
        m_erreur->setText(tr("Le service d’épargne n’est pas disponible."));
        m_erreur->show();
        return;
    }
    const Resultat resultat = m_service->ajouter_versement(
        m_objectif_id, montant, m_date->date(), m_note->text(), m_transaction->currentData().toInt());
    if (!resultat.est_succes()) {
        m_erreur->setText(resultat.message());
        m_erreur->show();
        return;
    }
    QDialog::accept();
}
