// ----------------------------------------------------------------------------
// barre_filtres.cpp
// Role : implementation de barre_filtres.h.
// Module : M4 (transactions) pour l'usage, M6 pour la maquette   Date : 03/12/2026
// ----------------------------------------------------------------------------
#include "barre_filtres.h"
#include "ui_barre_filtres.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/formatage_montant.h"
#include "ui/composants.h"
#include "ui/theme.h"

BarreFiltres::BarreFiltres(DepotCompte *comptes, DepotCategorie *categories, QWidget *parent)
    : QWidget(parent)
    , m_ui(new Ui::BarreFiltres)
    , m_comptes(comptes)
    , m_categories(categories)
{
    m_ui->setupUi(this);

    Composants::habiller_bouton(m_ui->bouton_reinitialiser, Composants::Variante::Secondaire);
    Composants::habiller_bouton(m_ui->bouton_ce_mois, Composants::Variante::Secondaire);
    Composants::habiller_bouton(m_ui->bouton_mois_dernier, Composants::Variante::Secondaire);
    Theme::appliquer_variante(m_ui->label_erreur, QStringLiteral("etiquetteErreur"));
    Theme::appliquer_variante(m_ui->label_resume, QStringLiteral("etiquetteSecondaire"));
    m_ui->label_erreur->clear();
    m_ui->label_erreur->setVisible(false);

    remplir_listes();
    activer_dates();

    m_ui->champ_date_min->setDate(QDate::currentDate());
    m_ui->champ_date_max->setDate(QDate::currentDate());

    connect(m_ui->champ_texte, &QLineEdit::textChanged, this, &BarreFiltres::sur_texte_modifie);
    connect(m_ui->combo_compte, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &BarreFiltres::sur_critere_modifie);
    connect(m_ui->combo_categorie, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &BarreFiltres::sur_critere_modifie);
    connect(m_ui->combo_type, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &BarreFiltres::sur_critere_modifie);
    connect(m_ui->champ_date_min, &QDateEdit::dateChanged, this, &BarreFiltres::sur_critere_modifie);
    connect(m_ui->champ_date_max, &QDateEdit::dateChanged, this, &BarreFiltres::sur_critere_modifie);
    connect(m_ui->case_date_min, &QCheckBox::toggled, this, &BarreFiltres::sur_critere_modifie);
    connect(m_ui->case_date_max, &QCheckBox::toggled, this, &BarreFiltres::sur_critere_modifie);
    connect(m_ui->champ_montant_min, &QLineEdit::textChanged, this, &BarreFiltres::sur_critere_modifie);
    connect(m_ui->champ_montant_max, &QLineEdit::textChanged, this, &BarreFiltres::sur_critere_modifie);
    connect(m_ui->bouton_reinitialiser, &QPushButton::clicked, this, &BarreFiltres::sur_reinitialiser);
    connect(m_ui->bouton_ce_mois, &QPushButton::clicked, this, &BarreFiltres::sur_ce_mois);
    connect(m_ui->bouton_mois_dernier, &QPushButton::clicked, this, &BarreFiltres::sur_mois_dernier);
}

BarreFiltres::~BarreFiltres()
{
    delete m_ui;
}

void BarreFiltres::remplir_listes()
{
    // La premiere entree est la valeur neutre : elle doit exister pour que l'utilisateur
    // puisse revenir a « tous les comptes ». On lit currentData(), jamais le texte.
    m_ui->combo_compte->addItem(tr("Tous les comptes"), 0);
    if (m_comptes != nullptr) {
        const QList<Compte> comptes = m_comptes->lister();
        for (const Compte &compte : comptes)
            m_ui->combo_compte->addItem(compte.nom, compte.id);
    }

    m_ui->combo_categorie->addItem(tr("Toutes les catégories"), 0);
    if (m_categories != nullptr) {
        const QList<Categorie> categories = m_categories->lister();
        for (const Categorie &categorie : categories)
            m_ui->combo_categorie->addItem(categorie.nom, categorie.id);
    }

    m_ui->combo_type->addItem(tr("Tous les types"), int(TypeFiltre::tous));
    m_ui->combo_type->addItem(tr("Revenus"), int(TypeFiltre::revenu));
    m_ui->combo_type->addItem(tr("Dépenses"), int(TypeFiltre::depense));
}

void BarreFiltres::activer_dates()
{
    m_ui->champ_date_min->setEnabled(m_ui->case_date_min->isChecked());
    m_ui->champ_date_max->setEnabled(m_ui->case_date_max->isChecked());
}

FiltreTransactions BarreFiltres::filtre() const
{
    FiltreTransactions filtre;

    filtre.compte_id = m_ui->combo_compte->currentData().toInt();
    filtre.categorie_id = m_ui->combo_categorie->currentData().toInt();
    filtre.type = TypeFiltre(m_ui->combo_type->currentData().toInt());

    // Une date sans sa case cochee n'est pas un critere : c'est tout l'interet des cases.
    if (m_ui->case_date_min->isChecked())
        filtre.date_min = m_ui->champ_date_min->date();
    if (m_ui->case_date_max->isChecked())
        filtre.date_max = m_ui->champ_date_max->date();

    qint64 minimum = 0;
    qint64 maximum = 0;
    if (lire_borne(m_ui->champ_montant_min->text(), &minimum, true))
        filtre.montant_min = minimum;
    if (lire_borne(m_ui->champ_montant_max->text(), &maximum, false))
        filtre.montant_max = maximum;

    return filtre;
}

bool BarreFiltres::lire_borne(const QString &texte, qint64 *valeur, bool est_minimum) const
{
    if (texte.trimmed().isEmpty())
        return false;

    bool lisible = false;
    const qint64 montant = lire_montant(texte, &lisible);
    if (!lisible || montant < 0) {
        // On ne devine pas : on le dit, et le critere est ignore plutot que d'etre faux.
        auto *etiquette = const_cast<QLabel *>(m_ui->label_erreur);
        etiquette->setText(est_minimum ? tr("Le montant minimum doit être un nombre entier.")
                                       : tr("Le montant maximum doit être un nombre entier."));
        etiquette->setVisible(true);
        return false;
    }
    *valeur = montant;
    return true;
}

QString BarreFiltres::texte() const
{
    return m_ui->champ_texte->text();
}

void BarreFiltres::reinitialiser()
{
    // Un seul beginReset : on bloque les signaux pour ne pas recharger dix fois de suite.
    const QSignalBlocker bloque_texte(m_ui->champ_texte);
    const QSignalBlocker bloque_compte(m_ui->combo_compte);
    const QSignalBlocker bloque_categorie(m_ui->combo_categorie);
    const QSignalBlocker bloque_type(m_ui->combo_type);
    const QSignalBlocker bloque_min(m_ui->champ_date_min);
    const QSignalBlocker bloque_max(m_ui->champ_date_max);
    const QSignalBlocker bloque_case_min(m_ui->case_date_min);
    const QSignalBlocker bloque_case_max(m_ui->case_date_max);
    const QSignalBlocker bloque_montant_min(m_ui->champ_montant_min);
    const QSignalBlocker bloque_montant_max(m_ui->champ_montant_max);

    m_ui->champ_texte->clear();
    m_ui->combo_compte->setCurrentIndex(0);
    m_ui->combo_categorie->setCurrentIndex(0);
    m_ui->combo_type->setCurrentIndex(0);
    m_ui->case_date_min->setChecked(false);
    m_ui->case_date_max->setChecked(false);
    m_ui->champ_montant_min->clear();
    m_ui->champ_montant_max->clear();
    m_ui->label_erreur->clear();
    m_ui->label_erreur->setVisible(false);
    activer_dates();
}

void BarreFiltres::afficher_resume(int visibles, int total)
{
    // Deux nombres, parce que « 3 opérations » ne dit pas si c'est tout ou si un filtre
    // en cache 12. C'est la question que se pose l'utilisateur, pas celle du developpeur.
    m_ui->label_resume->setText(tr("%1 opération(s) affichée(s) sur %2").arg(visibles).arg(total));
}

void BarreFiltres::sur_texte_modifie()
{
    emit filtre_modifie();
}

void BarreFiltres::sur_critere_modifie()
{
    activer_dates();
    m_ui->label_erreur->setVisible(false);
    emit filtre_modifie();
}

void BarreFiltres::sur_reinitialiser()
{
    reinitialiser();
    emit filtre_modifie();
}

void BarreFiltres::sur_ce_mois()
{
    const QDate aujourd_hui = QDate::currentDate();
    {
        const QSignalBlocker bloque(m_ui->case_date_min);
        m_ui->case_date_min->setChecked(true);
        m_ui->champ_date_min->setDate(QDate(aujourd_hui.year(), aujourd_hui.month(), 1));
    }
    {
        const QSignalBlocker bloque(m_ui->case_date_max);
        m_ui->case_date_max->setChecked(true);
        m_ui->champ_date_max->setDate(QDate(aujourd_hui.year(), aujourd_hui.month(),
                                            aujourd_hui.daysInMonth()));
    }
    activer_dates();
    emit filtre_modifie();
}

void BarreFiltres::sur_mois_dernier()
{
    const QDate aujourd_hui = QDate::currentDate();
    const QDate premier = QDate(aujourd_hui.year(), aujourd_hui.month(), 1).addMonths(-1);
    {
        const QSignalBlocker bloque(m_ui->case_date_min);
        m_ui->case_date_min->setChecked(true);
        m_ui->champ_date_min->setDate(premier);
    }
    {
        const QSignalBlocker bloque(m_ui->case_date_max);
        m_ui->case_date_max->setChecked(true);
        m_ui->champ_date_max->setDate(QDate(premier.year(), premier.month(), premier.daysInMonth()));
    }
    activer_dates();
    emit filtre_modifie();
}
