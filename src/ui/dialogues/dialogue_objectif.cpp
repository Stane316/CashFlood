#include "dialogue_objectif.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QVBoxLayout>

#include "core/formatage_montant.h"
#include "core/modele/filtre_transactions.h"
#include "core/services/service_epargne.h"
#include "core/services/service_transaction.h"
#include "ui/champs/champ_montant.h"
#include "ui/theme.h"

DialogueObjectif::DialogueObjectif(ServiceEpargne *service, ServiceTransaction *transactions,
                                   QWidget *parent)
    : QDialog(parent), m_service(service), m_transactions(transactions)
{
    construire(nullptr);
}

DialogueObjectif::DialogueObjectif(ServiceEpargne *service, ServiceTransaction *transactions,
                                   const ObjectifEpargne &objectif, QWidget *parent)
    : QDialog(parent), m_service(service), m_transactions(transactions),
      m_objectif(objectif), m_modification(true)
{
    construire(&m_objectif);
}

void DialogueObjectif::construire(const ObjectifEpargne *o)
{
    setWindowTitle(o == nullptr ? tr("Nouvel objectif d’épargne") : tr("Modifier l’objectif"));
    auto *racine = new QVBoxLayout(this);
    auto *formulaire = new QFormLayout;
    m_nom = new QLineEdit(this);
    m_nom->setMaxLength(ServiceEpargne::NOM_LONGUEUR_MAX);
    m_cible = new QLineEdit(this);
    m_cible->setPlaceholderText(tr("Ex. 300 000"));
    m_a_echeance = new QCheckBox(tr("Définir une échéance"), this);
    m_echeance = new QDateEdit(QDate::currentDate(), this);
    m_echeance->setCalendarPopup(true);
    m_echeance->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    auto *ligne_date = new QWidget(this);
    auto *ligne_date_layout = new QHBoxLayout(ligne_date);
    ligne_date_layout->setContentsMargins(0, 0, 0, 0);
    ligne_date_layout->addWidget(m_a_echeance);
    ligne_date_layout->addWidget(m_echeance);
    formulaire->addRow(tr("Nom"), m_nom);
    formulaire->addRow(tr("Montant cible (FCFA)"), m_cible);
    formulaire->addRow(tr("Échéance"), ligne_date);
    m_note = new QLineEdit(this);
    m_note->setMaxLength(ServiceEpargne::NOTE_LONGUEUR_MAX);
    formulaire->addRow(tr("Note"), m_note);

    m_erreur = new QLabel(this);
    m_erreur->setWordWrap(true);
    Theme::appliquer_variante(m_erreur, QStringLiteral("etiquetteErreur"));
    m_erreur->hide();

    if (o == nullptr) {
        m_premier_versement = new QLineEdit(this);
        m_premier_versement->setPlaceholderText(tr("Facultatif"));
        m_date_premier = new QDateEdit(QDate::currentDate(), this);
        m_date_premier->setCalendarPopup(true);
        m_date_premier->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
        m_note_premier = new QLineEdit(this);
        m_note_premier->setMaxLength(ServiceEpargne::NOTE_LONGUEUR_MAX);
        m_transaction = new QComboBox(this);
        charger_transactions();
        formulaire->addRow(tr("Premier versement (FCFA)"), m_premier_versement);
        formulaire->addRow(tr("Date du versement"), m_date_premier);
        formulaire->addRow(tr("Note du versement"), m_note_premier);
        formulaire->addRow(tr("Transaction liée (facultatif)"), m_transaction);
        ChampMontant::installer(m_premier_versement, m_erreur, false);
    } else {
        m_nom->setText(o->nom);
        m_cible->setText(formater_montant(o->montant_cible_cents));
        m_a_echeance->setChecked(o->date_echeance.isValid());
        if (o->date_echeance.isValid()) m_echeance->setDate(o->date_echeance);
        m_echeance->setEnabled(o->date_echeance.isValid());
        m_note->setText(o->note);
    }
    ChampMontant::installer(m_cible, m_erreur, false);
    racine->addLayout(formulaire);
    racine->addWidget(m_erreur);
    auto *boutons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    boutons->button(QDialogButtonBox::Save)->setText(tr("Enregistrer"));
    boutons->button(QDialogButtonBox::Cancel)->setText(tr("Annuler"));
    racine->addWidget(boutons);
    connect(m_a_echeance, &QCheckBox::toggled, m_echeance, &QWidget::setEnabled);
    connect(boutons, &QDialogButtonBox::accepted, this, &DialogueObjectif::accept);
    connect(boutons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void DialogueObjectif::charger_transactions()
{
    m_transaction->addItem(tr("Aucune"), 0);
    if (m_transactions == nullptr) return;
    const QList<Transaction> liste = m_transactions->rechercher(FiltreTransactions());
    const int limite = qMin(500, liste.size());
    for (int i = 0; i < limite; ++i) {
        const Transaction &t = liste.at(i);
        QString titre = QStringLiteral("#%1 · %2 · %3 · %4")
                            .arg(t.id).arg(t.date_operation.toString(Qt::ISODate))
                            .arg(formater_montant(t.montant), t.description.left(50));
        m_transaction->addItem(titre, t.id);
    }
}

int DialogueObjectif::transaction_selectionnee() const
{
    return m_transaction == nullptr ? 0 : m_transaction->currentData().toInt();
}

void DialogueObjectif::accept()
{
    bool lisible = false;
    const qint64 cible = lire_montant(m_cible->text(), &lisible);
    if (!lisible) {
        m_erreur->setText(tr("Saisissez un montant cible valide."));
        m_erreur->show();
        return;
    }
    ObjectifEpargne o = m_objectif;
    o.nom = m_nom->text();
    o.montant_cible_cents = cible;
    o.date_echeance = m_a_echeance->isChecked() ? m_echeance->date() : QDate();
    o.note = m_note->text();
    Resultat resultat = Resultat::erreur(tr("Le service d’épargne n’est pas disponible."));
    if (m_modification) {
        resultat = m_service->modifier(o);
    } else {
        bool versement_lisible = true;
        qint64 premier = 0;
        if (!m_premier_versement->text().trimmed().isEmpty()) {
            premier = lire_montant(m_premier_versement->text(), &versement_lisible);
        }
        if (!versement_lisible) {
            m_erreur->setText(tr("Saisissez un premier versement valide."));
            m_erreur->show();
            return;
        }
        resultat = m_service->creer(o, premier, m_date_premier->date(), m_note_premier->text(),
                                    transaction_selectionnee());
    }
    if (!resultat.est_succes()) {
        m_erreur->setText(resultat.message());
        m_erreur->show();
        return;
    }
    QDialog::accept();
}
