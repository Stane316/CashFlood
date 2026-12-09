// ----------------------------------------------------------------------------
// dialogue_budget.cpp
// Role : implementation de dialogue_budget.h.
// Module : M5 (budgets et reglages), etage U   Auteur : Stane   Date : 03/12/2026
// ----------------------------------------------------------------------------
#include "dialogue_budget.h"
#include "ui_dialogue_budget.h"

#include <QListWidgetItem>
#include <QPushButton>

#include "core/formatage_montant.h"
#include "ui/champs/champ_montant.h"
#include "core/services/service_budget.h"
#include "core/services/service_categorie.h"
#include "ui/theme.h"

DialogueBudget::DialogueBudget(ServiceBudget *service_budget, ServiceCategorie *service_categorie,
                               QWidget *parent)
    : QDialog(parent)
    , m_ui(new Ui::DialogueBudget)
    , m_service_budget(service_budget)
    , m_service_categorie(service_categorie)
    , m_budget_id(0)
{
    m_ui->setupUi(this);
    setWindowTitle(tr("Nouveau budget"));

    // La longueur permise vient du service : l'interface ne recopie aucune regle (RM-B1).
    m_ui->champ_nom->setMaxLength(ServiceBudget::NOM_LONGUEUR_MAX);
    m_ui->boutons->button(QDialogButtonBox::Save)->setText(tr("Enregistrer"));
    m_ui->boutons->button(QDialogButtonBox::Cancel)->setText(tr("Annuler"));
    Theme::appliquer_variante(m_ui->etiquette_erreur, QStringLiteral("etiquetteErreur"));
    m_ui->etiquette_erreur->clear();

    connect(m_ui->boutons, &QDialogButtonBox::accepted, this, &DialogueBudget::accept);
    connect(m_ui->boutons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    preparer(QList<int>());
}

DialogueBudget::DialogueBudget(ServiceBudget *service_budget, ServiceCategorie *service_categorie,
                               const Budget &budget, QWidget *parent)
    : DialogueBudget(service_budget, service_categorie, parent)
{
    // Delegation : le premier constructeur a deja tout prepare ; on ne fait que pre-remplir.
    m_budget_id = budget.id;
    setWindowTitle(tr("Modifier le budget"));
    m_ui->champ_nom->setText(budget.nom);
    m_ui->champ_plafond->setText(formater_montant(budget.plafond));

    // C14 : plafond en chiffres seulement, message sous le champ en cas de refus.
    m_saisie_plafond = ChampMontant::installer(m_ui->champ_plafond, m_ui->etiquette_erreur,
                                               false);
    preparer(budget.categories_ids);
}

DialogueBudget::~DialogueBudget()
{
    delete m_ui;
}

void DialogueBudget::preparer(const QList<int> &cochees)
{
    m_ui->liste_categories->clear();
    const QList<Categorie> categories = m_service_categorie->lister();
    for (const Categorie &categorie : categories) {
        QListWidgetItem *element = new QListWidgetItem(categorie.nom, m_ui->liste_categories);
        element->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        element->setCheckState(cochees.contains(categorie.id) ? Qt::Checked : Qt::Unchecked);
        // L'identifiant voyage avec la ligne : on ne retrouve jamais une categorie par son nom
        // (piège de la fiche M3, repris ici).
        element->setData(Qt::UserRole, categorie.id);
    }
}

void DialogueBudget::montrer_erreur(const QString &message)
{
    m_ui->etiquette_erreur->setText(message);
}

Resultat DialogueBudget::enregistrer(qint64 plafond, const QList<int> &categories_ids)
{
    // Resultat n'a pas de constructeur public : on retourne directement dans chaque branche
    // (piege classique, note dans la fiche M5 §5.1).
    if (m_budget_id == 0) {
        return m_service_budget->creer(m_ui->champ_nom->text(), plafond, categories_ids);
    }

    Budget budget;
    budget.id = m_budget_id;
    budget.nom = m_ui->champ_nom->text();
    budget.plafond = plafond;
    budget.categories_ids = categories_ids;
    return m_service_budget->modifier(budget);
}

void DialogueBudget::accept()
{
    montrer_erreur(QString());

    bool plafond_lisible = false;
    const qint64 plafond = lire_montant(m_ui->champ_plafond->text(), &plafond_lisible);
    // R02 de la fiche : quand le champ du nom est vide AUSSI, c'est le NOM que le service doit
    // signaler en premier. On lui passe donc 0 pour un plafond illisible et on le laisse
    // parler : la regle d'ordre reste dans le service, pas ici.
    if (!plafond_lisible && !m_ui->champ_nom->text().trimmed().isEmpty()) {
        montrer_erreur(
            tr("Le plafond doit être un nombre entier de FCFA (par exemple 50 000)."));
        m_ui->champ_plafond->setFocus();
        m_ui->champ_plafond->selectAll();
        return;
    }

    QList<int> categories_ids;
    for (int i = 0; i < m_ui->liste_categories->count(); ++i) {
        const QListWidgetItem *element = m_ui->liste_categories->item(i);
        if (element->checkState() == Qt::Checked) {
            categories_ids.append(element->data(Qt::UserRole).toInt());
        }
    }

    const Resultat resultat = enregistrer(plafond_lisible ? plafond : 0, categories_ids);
    if (!resultat.est_succes()) {
        // Le message est celui du service, mot pour mot : l'interface ne reecrit aucune regle
        // de RM-B1 (nom obligatoire, plafond positif, au moins une categorie).
        montrer_erreur(resultat.message());
        return; // la fenetre reste ouverte : la saisie n'est pas perdue
    }

    // Le service a enregistre le nom NETTOYE (espaces retires) : c'est lui qu'on rend a la
    // page, pas ce que l'utilisateur a tape.
    m_nom_enregistre = m_ui->champ_nom->text().trimmed();
    QDialog::accept();
}
