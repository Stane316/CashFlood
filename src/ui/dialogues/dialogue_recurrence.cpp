#include "dialogue_recurrence.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QIntValidator>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include "core/services/service_compte.h"
#include "core/services/service_categorie.h"

DialogueRecurrence::DialogueRecurrence(ServiceCompte *comptes, ServiceCategorie *categories,
                                       const Recurrence &r, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(r.id > 0 ? tr("Modifier une récurrence") : tr("Nouvelle récurrence"));
    setModal(true); resize(430, 430);
    auto *layout = new QVBoxLayout(this); auto *form = new QFormLayout;
    m_nom = new QLineEdit(this); m_nom->setMaxLength(80); m_nom->setObjectName(QStringLiteral("nom_recurrence")); form->addRow(tr("Nom"), m_nom);
    m_type = new QComboBox(this); m_type->setObjectName(QStringLiteral("type_recurrence")); m_type->addItem(tr("Dépense"), int(TypeTransaction::depense)); m_type->addItem(tr("Revenu"), int(TypeTransaction::revenu)); form->addRow(tr("Type"), m_type);
    m_montant = new QLineEdit(this); m_montant->setObjectName(QStringLiteral("montant_recurrence")); m_montant->setValidator(new QIntValidator(1, 1000000000, m_montant)); m_montant->setPlaceholderText(tr("Montant entier en FCFA")); form->addRow(tr("Montant (FCFA)"), m_montant);
    m_compte = new QComboBox(this); m_compte->setObjectName(QStringLiteral("compte_recurrence")); if (comptes) for (const Compte &c : comptes->lister()) m_compte->addItem(c.nom, c.id); form->addRow(tr("Compte"), m_compte);
    m_categorie = new QComboBox(this); m_categorie->setObjectName(QStringLiteral("categorie_recurrence")); if (categories) for (const Categorie &c : categories->lister()) m_categorie->addItem(c.nom, c.id); form->addRow(tr("Catégorie"), m_categorie);
    m_periode = new QComboBox(this); m_periode->setObjectName(QStringLiteral("periode_recurrence")); m_periode->addItem(tr("Chaque mois"), int(PeriodeRecurrence::Mensuelle)); m_periode->addItem(tr("Chaque semaine"), int(PeriodeRecurrence::Hebdomadaire)); form->addRow(tr("Période"), m_periode);
    m_jour_mois = new QSpinBox(this); m_jour_mois->setObjectName(QStringLiteral("jour_mois_recurrence")); m_jour_mois->setRange(1,31); form->addRow(tr("Jour du mois"), m_jour_mois);
    m_jour_semaine = new QComboBox(this); m_jour_semaine->setObjectName(QStringLiteral("jour_semaine_recurrence")); m_jour_semaine->addItem(tr("Lundi"),1); m_jour_semaine->addItem(tr("Mardi"),2); m_jour_semaine->addItem(tr("Mercredi"),3); m_jour_semaine->addItem(tr("Jeudi"),4); m_jour_semaine->addItem(tr("Vendredi"),5); m_jour_semaine->addItem(tr("Samedi"),6); m_jour_semaine->addItem(tr("Dimanche"),7); form->addRow(tr("Jour de semaine"), m_jour_semaine);
    m_debut = new QDateEdit(QDate::currentDate(), this); m_debut->setObjectName(QStringLiteral("debut_recurrence")); m_debut->setCalendarPopup(true); m_debut->setDisplayFormat(QStringLiteral("dd/MM/yyyy")); form->addRow(tr("Début"), m_debut);
    m_sans_fin = new QCheckBox(tr("Sans date de fin"), this); m_sans_fin->setObjectName(QStringLiteral("sans_fin_recurrence")); m_sans_fin->setChecked(true); form->addRow(QString(), m_sans_fin);
    m_fin = new QDateEdit(QDate::currentDate(), this); m_fin->setObjectName(QStringLiteral("fin_recurrence")); m_fin->setCalendarPopup(true); m_fin->setDisplayFormat(QStringLiteral("dd/MM/yyyy")); form->addRow(tr("Fin (incluse)"), m_fin);
    m_note = new QLineEdit(this); m_note->setMaxLength(200); form->addRow(tr("Note (facultative)"), m_note);
    layout->addLayout(form);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Save)->setText(tr("Enregistrer"));
    connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
        if (m_nom->text().trimmed().isEmpty() || m_montant->text().toLongLong() <= 0 || m_compte->currentData().toInt() <= 0 || m_categorie->currentData().toInt() <= 0) {
            QMessageBox::warning(this, tr("Récurrence incomplète"), tr("Renseignez le nom, un montant, un compte et une catégorie.")); return;
        }
        if (!m_sans_fin->isChecked() && m_fin->date() < m_debut->date()) {
            QMessageBox::warning(this, tr("Dates invalides"), tr("La date de fin doit être égale ou postérieure au début.")); return;
        }
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
    connect(m_periode, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &DialogueRecurrence::changer_periode);
    connect(m_sans_fin, &QCheckBox::toggled, m_fin, &QWidget::setDisabled);
    m_nom->setText(r.nom); m_montant->setText(r.montant_cents > 0 ? QString::number(r.montant_cents) : QString());
    int i = m_type->findData(int(r.type)); if (i >= 0) m_type->setCurrentIndex(i);
    i = m_compte->findData(r.compte_id); if (i >= 0) m_compte->setCurrentIndex(i);
    i = m_categorie->findData(r.categorie_id); if (i >= 0) m_categorie->setCurrentIndex(i);
    i = m_periode->findData(int(r.periode)); if (i >= 0) m_periode->setCurrentIndex(i);
    m_jour_mois->setValue(r.jour_du_mois); m_jour_semaine->setCurrentIndex(qMax(0, r.jour_de_semaine-1));
    if (r.date_debut.isValid()) m_debut->setDate(r.date_debut);
    if (r.date_fin.isValid()) { m_sans_fin->setChecked(false); m_fin->setDate(r.date_fin); }
    m_note->setText(r.note); changer_periode(m_periode->currentIndex());
}

void DialogueRecurrence::changer_periode(int)
{
    const bool mensuel = m_periode->currentData().toInt() == int(PeriodeRecurrence::Mensuelle);
    m_jour_mois->setVisible(mensuel); m_jour_semaine->setVisible(!mensuel);
}

Recurrence DialogueRecurrence::recurrence() const
{
    Recurrence r; r.nom = m_nom->text().trimmed(); r.type = TypeTransaction(m_type->currentData().toInt());
    r.montant_cents = m_montant->text().toLongLong(); r.compte_id = m_compte->currentData().toInt(); r.categorie_id = m_categorie->currentData().toInt();
    r.periode = PeriodeRecurrence(m_periode->currentData().toInt()); r.jour_du_mois = m_jour_mois->value(); r.jour_de_semaine = m_jour_semaine->currentData().toInt();
    r.date_debut = m_debut->date(); r.date_fin = m_sans_fin->isChecked() ? QDate() : m_fin->date(); r.note = m_note->text().trimmed(); return r;
}
