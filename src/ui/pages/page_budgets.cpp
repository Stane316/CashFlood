// ----------------------------------------------------------------------------
// page_budgets.cpp
// Role : implementation de page_budgets.h.
// Module : M5 (budgets et reglages), etage U   Date : 03/12/2026
// ----------------------------------------------------------------------------
#include "page_budgets.h"
#include "ui_page_budgets.h"

#include <QDate>
#include <QHash>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QProgressBar>
#include <QPushButton>
#include <QStringList>
#include <QTableWidget>

#include "core/formatage_montant.h"
#include "core/services/service_budget.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "core/services/service_donnees.h"
#include "core/services/service_parametres.h"
#include "core/services/service_transaction.h"
#include "ui/composants.h"
#include "ui/dialogues/dialogue_budget.h"
#include "ui/dialogues/dialogue_parametres.h"
#include "ui/icones.h"
#include "ui/retours.h"
#include "ui/theme.h"

namespace
{
// Colonnes du tableau : un nom plutot qu'un numero (RT-15), sinon « colonne 4 » ne veut rien
// dire dans six mois.
enum Colonne { COL_NOM = 0, COL_CATEGORIES, COL_DEPENSE, COL_PLAFOND, COL_RESTE, COL_PROGRESSION };

// A partir de quel pourcentage la barre passe en avertissement. La valeur est ici, une seule
// fois, et la recette R08 de la fiche la verifie a l'ecran.
const int SEUIL_ALERTE = 80;

QString format_date(const QDate &date)
{
    // Locale francaise explicite : sinon le mois s'ecrit dans la langue du systeme.
    return QLocale(QLocale::French).toString(date, QStringLiteral("d MMMM yyyy"));
}
} // namespace

PageBudgets::PageBudgets(ServiceBudget *service_budget, ServiceCategorie *service_categorie,
                         ServiceParametres *service_parametres,
                         ServiceTransaction *service_transaction, ServiceCompte *service_compte,
                         ServiceDonnees *service_donnees, QWidget *parent)
    : QWidget(parent)
    , m_ui(new Ui::PageBudgets)
    , m_service_budget(service_budget)
    , m_service_categorie(service_categorie)
    , m_service_parametres(service_parametres)
    , m_service_transaction(service_transaction)
    , m_service_compte(service_compte)
    , m_service_donnees(service_donnees)
{
    m_ui->setupUi(this);

    // La periode est l'information qui commande tout le tableau : elle se lit en premier.
    Theme::appliquer_variante(m_ui->label_periode, QStringLiteral("etiquetteSecondaire"));
    Theme::appliquer_variante(m_ui->label_vide, QStringLiteral("etiquetteSecondaire"));

    // C8 : le tableau du produit. La colonne qui se lit s'etire ; les nombres et la barre
    // gardent leur largeur (sinon « 1 234 567 FCFA » se coupe).
    QHeaderView *entetes = m_ui->tableau_budgets->horizontalHeader();
    entetes->setSectionResizeMode(QHeaderView::Stretch);
    entetes->setSectionResizeMode(COL_DEPENSE, QHeaderView::ResizeToContents);
    entetes->setSectionResizeMode(COL_PLAFOND, QHeaderView::ResizeToContents);
    entetes->setSectionResizeMode(COL_RESTE, QHeaderView::ResizeToContents);
    entetes->setSectionResizeMode(COL_PROGRESSION, QHeaderView::Fixed);
    m_ui->tableau_budgets->setColumnWidth(COL_PROGRESSION, 200);

    // C5 : le retour d'action se place sous l'en-tete de periode, la ou l'oeil revient apres
    // un clic. Il s'efface seul : aucun « OK » a cliquer.
    m_message = new MessageAction(this);
    m_ui->disposition_principale->insertWidget(1, m_message);
    m_message->setVisible(false);

    // C2 : les quatre boutons passent par le composant commun, comme sur les autres pages.
    Composants::habiller_bouton(m_ui->bouton_ajouter, Composants::Variante::Principal,
                                Icones::Nom::Ajouter);
    Composants::habiller_bouton(m_ui->bouton_modifier, Composants::Variante::Secondaire,
                                Icones::Nom::Modifier);
    Composants::habiller_bouton(m_ui->bouton_supprimer, Composants::Variante::Danger,
                                Icones::Nom::Supprimer);
    Composants::habiller_bouton(m_ui->bouton_reglages, Composants::Variante::Secondaire,
                                Icones::Nom::Reglages);

    connect(m_ui->bouton_ajouter, &QPushButton::clicked, this, &PageBudgets::ajouter);
    connect(m_ui->bouton_modifier, &QPushButton::clicked, this, &PageBudgets::modifier);
    connect(m_ui->bouton_supprimer, &QPushButton::clicked, this, &PageBudgets::supprimer);
    connect(m_ui->bouton_reglages, &QPushButton::clicked, this, &PageBudgets::ouvrir_reglages);
    connect(m_ui->tableau_budgets, &QTableWidget::itemSelectionChanged, this,
            &PageBudgets::mettre_a_jour_boutons);
    // Double-clic = modifier, le geste attendu sur une liste (meme choix que les autres pages).
    connect(m_ui->tableau_budgets, &QTableWidget::cellDoubleClicked, this,
            &PageBudgets::modifier);

    // Abonnements (RT-17) : faits UNE fois, ici, jamais dans recharger() — sinon chaque
    // rechargement ajouterait une connexion, et la page se rechargerait de plus en plus vite.
    connect(m_service_budget, &ServiceBudget::budgets_modifies, this, &PageBudgets::recharger);
    connect(m_service_categorie, &ServiceCategorie::categories_modifiees, this,
            &PageBudgets::recharger);
    connect(m_service_parametres, &ServiceParametres::parametres_modifies, this,
            &PageBudgets::recharger);
    // Etape U6 de la fiche M5 : une depense change « Depense », supprimer un compte supprime
    // ses operations, remettre a zero efface les budgets. Sans ces trois lignes, la page
    // afficherait des chiffres faux jusqu'au redemarrage.
    connect(m_service_transaction, &ServiceTransaction::transactions_modifiees, this,
            &PageBudgets::recharger);
    connect(m_service_compte, &ServiceCompte::comptes_modifies, this, &PageBudgets::recharger);
    connect(m_service_donnees, &ServiceDonnees::donnees_reinitialisees, this,
            &PageBudgets::recharger);

    recharger();
}

PageBudgets::~PageBudgets()
{
    delete m_ui;
}

int PageBudgets::id_selectionne() const
{
    const int ligne = m_ui->tableau_budgets->currentRow();
    if (ligne < 0 || m_ui->tableau_budgets->selectedItems().isEmpty())
        return 0;
    const QTableWidgetItem *cellule = m_ui->tableau_budgets->item(ligne, COL_NOM);
    return cellule == nullptr ? 0 : cellule->data(Qt::UserRole).toInt();
}

QString PageBudgets::nom_de_la_ligne(int ligne) const
{
    const QTableWidgetItem *cellule = m_ui->tableau_budgets->item(ligne, COL_NOM);
    return cellule == nullptr ? QString() : cellule->text();
}

void PageBudgets::recharger()
{
    // On retient la selection AVANT de vider : sinon chaque rechargement ferait perdre la
    // ligne choisie par l'utilisateur.
    const int id_a_reselectionner = id_selectionne();

    // Une seule date pour tout le rechargement : la periode affichee et les depenses ne
    // peuvent pas se contredire si minuit tombe entre deux lectures.
    const QDate aujourd_hui = QDate::currentDate();
    const PeriodeBudgetaire periode = m_service_budget->periode_courante(aujourd_hui);
    m_ui->label_periode->setText(
        tr("Période en cours : du %1 au %2")
            .arg(format_date(periode.debut()), format_date(periode.fin())));

    QHash<int, QString> noms_categories;
    const QList<Categorie> categories = m_service_categorie->lister();
    for (const Categorie &categorie : categories)
        noms_categories.insert(categorie.id, categorie.nom);

    const QList<ProgressionBudget> progressions = m_service_budget->progressions(aujourd_hui);
    QTableWidget *tableau = m_ui->tableau_budgets;

    // Bloque les signaux pendant la reconstruction : sinon itemSelectionChanged se declenche a
    // chaque ligne supprimee et ajoutee, et les boutons sont recalcules pour rien.
    const bool etait_bloque = tableau->blockSignals(true);
    tableau->setRowCount(0);
    tableau->setRowCount(progressions.size());

    int ligne_a_selectionner = -1;
    for (int ligne = 0; ligne < progressions.size(); ++ligne) {
        const ProgressionBudget &progression = progressions.at(ligne);
        const Budget &budget = progression.budget;

        QStringList noms;
        for (int id : budget.categories_ids) {
            if (noms_categories.contains(id))
                noms.append(noms_categories.value(id));
        }

        QTableWidgetItem *nom = Composants::cellule(budget.nom);
        nom->setData(Qt::UserRole, budget.id);
        tableau->setItem(ligne, COL_NOM, nom);
        tableau->setItem(ligne, COL_CATEGORIES,
                         Composants::cellule(noms.join(QStringLiteral(", "))));

        // Les trois montants sont alignes a droite. Seul le RESTE change de couleur, et
        // seulement quand il devient negatif : un tableau ou tout est vert ne signale plus
        // rien. Les couleurs viennent du theme, jamais d'un code ecrit ici.
        const Qt::Alignment a_droite = Qt::AlignRight | Qt::AlignVCenter;
        tableau->setItem(ligne, COL_DEPENSE,
                         Composants::cellule(formater_montant(progression.depense), a_droite));
        tableau->setItem(ligne, COL_PLAFOND,
                         Composants::cellule(formater_montant(budget.plafond), a_droite));
        tableau->setItem(ligne, COL_RESTE,
                         Composants::cellule_montant(formater_montant(progression.reste()),
                                                     progression.reste() < 0));

        // La barre est plafonnee a 100 (Qt ne sait pas dessiner 113 %), mais le texte dit la
        // verite, et il porte « depasse » : la couleur seule ne suffit pas a un daltonien.
        const int pourcentage = progression.pourcentage();
        QProgressBar *barre = new QProgressBar();
        barre->setRange(0, 100);
        barre->setValue(qMin(pourcentage, 100));
        barre->setFormat(progression.est_depasse() ? tr("%1 % — dépassé").arg(pourcentage)
                                                   : tr("%1 %").arg(pourcentage));
        const QString couleur = progression.est_depasse() ? Theme::negatif()
                                : (pourcentage >= SEUIL_ALERTE ? Theme::avertissement()
                                                               : Theme::positif());
        barre->setStyleSheet(QStringLiteral("QProgressBar { text-align: center; }"
                                            "QProgressBar::chunk { background-color: %1; }")
                                 .arg(couleur));
        tableau->setCellWidget(ligne, COL_PROGRESSION, barre);

        if (budget.id == id_a_reselectionner)
            ligne_a_selectionner = ligne;
    }

    if (ligne_a_selectionner >= 0)
        tableau->selectRow(ligne_a_selectionner);
    tableau->blockSignals(etait_bloque);

    // R01 : sans budget, on montre l'invitation et pas un tableau vide, qui ressemble a une
    // erreur de chargement.
    const bool vide = progressions.isEmpty();
    tableau->setVisible(!vide);
    m_ui->label_vide->setVisible(vide);
    mettre_a_jour_boutons();
}

void PageBudgets::mettre_a_jour_boutons()
{
    const bool selection = id_selectionne() != 0;
    m_ui->bouton_modifier->setEnabled(selection);
    m_ui->bouton_supprimer->setEnabled(selection);
}

void PageBudgets::ajouter()
{
    // Aucun rechargement ici : budgets_modifies() s'en charge si l'enregistrement reussit.
    // Deux chemins feraient recharger deux fois (piège note dans la fiche M5 §U4).
    DialogueBudget dialogue(m_service_budget, m_service_categorie, this);
    if (dialogue.exec() == QDialog::Accepted)
        m_message->afficher(tr("Le budget « %1 » a été créé.").arg(dialogue.nom_enregistre()));
}

void PageBudgets::modifier()
{
    const int id = id_selectionne();
    if (id == 0)
        return;

    // On relit le budget depuis le service plutot que depuis le tableau : le tableau n'affiche
    // que les NOMS des categories, pas leurs identifiants.
    const QList<Budget> budgets = m_service_budget->lister();
    for (const Budget &budget : budgets) {
        if (budget.id == id) {
            DialogueBudget dialogue(m_service_budget, m_service_categorie, budget, this);
            if (dialogue.exec() == QDialog::Accepted)
                m_message->afficher(
                    tr("Le budget « %1 » a été enregistré.").arg(dialogue.nom_enregistre()));
            return;
        }
    }

    // Le budget a disparu entre-temps : on rafraichit pour que l'ecran dise la verite.
    Composants::informer(this, tr("Budget introuvable"),
                         tr("Ce budget n'existe plus. La liste a été mise à jour."));
    recharger();
}

void PageBudgets::supprimer()
{
    const int id = id_selectionne();
    if (id == 0)
        return;

    const QString nom = nom_de_la_ligne(m_ui->tableau_budgets->currentRow());
    // R14/R15 : la suppression demande confirmation, et le texte dit que les operations ne sont
    // pas touchees — c'est la question que se pose l'utilisateur a cet instant.
    if (!Composants::confirmer(this, tr("Supprimer le budget"),
                               tr("Supprimer le budget « %1 » ? Vos opérations ne sont pas "
                                  "touchées, seul le plafond disparaît.")
                                   .arg(nom),
                               tr("Supprimer"), true)) {
        return;
    }

    const Resultat resultat = m_service_budget->supprimer(id);
    if (!resultat.est_succes()) {
        Composants::informer(this, tr("Suppression impossible"), resultat.message());
        return;
    }
    m_message->afficher(tr("Le budget « %1 » a été supprimé.").arg(nom));
}

void PageBudgets::ouvrir_reglages()
{
    DialogueParametres dialogue(m_service_parametres, this);
    if (dialogue.exec() == QDialog::Accepted) {
        // R16 : le titre de la page suit, parce que parametres_modifies() a fait recharger la
        // page. Le message ne fait que confirmer le geste.
        m_message->afficher(tr("Le jour de début des périodes est maintenant le %1.")
                                .arg(m_service_parametres->jour_debut_mois()));
    }
}
void PageBudgets::action_principale()
{
    ajouter();
}

void PageBudgets::supprimer_ligne()
{
    supprimer();
}

void PageBudgets::rafraichir_affichage()
{
    recharger();
}

void PageBudgets::effacer_filtres()
{
    // Cette page n'a pas de filtre : le geste n'a rien a faire.
}
