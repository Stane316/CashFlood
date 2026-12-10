#include "dialogue_rapport.h"

#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLocale>
#include <QSignalBlocker>
#include <QPushButton>
#include <QVBoxLayout>
#include "core/services/service_budget.h"

namespace {
QString date_courte(const QDate &date)
{
    return QLocale(QLocale::French).toString(date, QStringLiteral("d MMMM yyyy"));
}
}

DialogueRapport::DialogueRapport(ServiceBudget *budgets, QWidget *parent)
    : QDialog(parent), m_budgets(budgets)
{
    setObjectName(QStringLiteral("dialogue_rapport_mensuel"));
    setWindowTitle(tr("Rapport mensuel"));
    setModal(true);
    resize(420, 190);

    QDate aujourd_hui = QDate::currentDate();
    if (m_budgets) {
        const PeriodeBudgetaire courante = m_budgets->periode_courante(aujourd_hui);
        if (courante.est_valide()) {
            m_jour_debut = courante.debut().day();
            aujourd_hui = courante.debut();
        }
    }
    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout;
    m_mois = new QDateEdit(aujourd_hui, this);
    m_mois->setLocale(QLocale(QLocale::French));
    m_mois->setObjectName(QStringLiteral("mois_rapport"));
    m_mois->setCalendarPopup(true);
    m_mois->setDisplayFormat(QStringLiteral("MMMM yyyy"));
    form->addRow(tr("Période budgétaire"), m_mois);
    m_periode = new QLabel(this);
    m_periode->setObjectName(QStringLiteral("bornes_periode_rapport"));
    m_periode->setWordWrap(true);
    form->addRow(tr("Dates couvertes"), m_periode);
    layout->addLayout(form);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("Continuer"));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(m_mois, &QDateEdit::dateChanged, this, &DialogueRapport::actualiser_periode);
    actualiser_periode(aujourd_hui);
}

QDate DialogueRapport::date_reference() const
{
    if (!m_mois || !m_mois->date().isValid()) return QDate();
    return QDate(m_mois->date().year(), m_mois->date().month(), m_jour_debut);
}

void DialogueRapport::actualiser_periode(const QDate &date)
{
    if (!m_mois || !date.isValid()) return;
    const QDate ancre(date.year(), date.month(), m_jour_debut);
    if (m_mois->date() != ancre) {
        const QSignalBlocker bloque(m_mois);
        m_mois->setDate(ancre);
    }
    const PeriodeBudgetaire periode = m_budgets
        ? m_budgets->periode_courante(ancre) : PeriodeBudgetaire();
    m_periode->setText(periode.est_valide()
        ? tr("Du %1 au %2").arg(date_courte(periode.debut()), date_courte(periode.fin()))
        : tr("Période indisponible."));
}
