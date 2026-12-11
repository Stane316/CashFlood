// ----------------------------------------------------------------------------
// page_budgets.cpp
// Role : implementation de page_budgets.h.
// Module : M5 (budgets et reglages), etage U   Auteur : Stane   Date : 03/12/2026
// ----------------------------------------------------------------------------
#include "page_budgets.h"
#include "ui_page_budgets.h"

#include <QDate>
#include <QHBoxLayout>
#include <QHash>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QProgressBar>
#include <QPushButton>
#include <QStringList>
#include <QTableWidget>
#include <QTabWidget>
#include <QScrollArea>
#include <QFrame>
#include <QDateEdit>
#include <QDialog>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QLayout>
#include <QLayoutItem>

#include "core/formatage_montant.h"
#include "core/services/service_budget.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "core/services/service_donnees.h"
#include "core/services/service_epargne.h"
#include "core/services/service_recurrence.h"
#include "core/modele/recurrence.h"
#include "core/modele/objectif_epargne.h"
#include "core/services/service_parametres.h"
#include "core/services/service_transaction.h"
#include "ui/composants.h"
#include "ui/jetons.h"
#include "ui/dialogues/dialogue_budget.h"
#include "ui/dialogues/dialogue_recurrence.h"
#include "ui/dialogues/dialogue_objectif.h"
#include "ui/dialogues/dialogue_versement.h"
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

// Largeur de la colonne de progression, MESUREE le 05/12 : l'etiquette la plus longue du produit
// (« 113 % — dépassé », 123 px a la police de l'application), plus une barre qui reste lisible
// (60 px), plus l'espacement et les marges de cellule = 200 px.
// S8b : 260 px et non plus 200. Place disponible oblige, la barre de progression gagne 60 px
// et le libelle « 121 % — dépassé » ne touche plus le bord de la cellule.
const int LARGEUR_PROGRESSION = 260;

QString format_date(const QDate &date)
{
    // Locale francaise explicite : sinon le mois s'ecrit dans la langue du systeme.
    return QLocale(QLocale::French).toString(date, QStringLiteral("d MMMM yyyy"));
}
} // namespace

PageBudgets::PageBudgets(ServiceBudget *service_budget, ServiceCategorie *service_categorie,
                         ServiceParametres *service_parametres,
                         ServiceTransaction *service_transaction, ServiceCompte *service_compte,
                         ServiceDonnees *service_donnees, ServiceEpargne *service_epargne,
                         QWidget *parent)
    : QWidget(parent)
    , m_ui(new Ui::PageBudgets)
    , m_service_budget(service_budget)
    , m_service_categorie(service_categorie)
    , m_service_parametres(service_parametres)
    , m_service_transaction(service_transaction)
    , m_service_compte(service_compte)
    , m_service_donnees(service_donnees)
    , m_service_epargne(service_epargne)
{
    m_ui->setupUi(this);

    // S13 : les deux espaces financiers sont des onglets construits en C++ afin de préserver
    // la maquette .ui existante et de garder la carte lisible à 960×600.
    QTabWidget *onglets = new QTabWidget(this);
    m_onglets = onglets;
    QWidget *onglet_budgets = new QWidget(onglets);
    m_layout_budgets = new QVBoxLayout(onglet_budgets);
    m_layout_budgets->setContentsMargins(0, 0, 0, 0);
    QVBoxLayout *ancienne_disposition = m_ui->disposition_principale;
    while (ancienne_disposition->count() > 0) {
        QLayoutItem *item = ancienne_disposition->takeAt(0);
        if (item->layout() != nullptr) {
            QLayout *sous_disposition = item->layout();
            sous_disposition->setParent(nullptr);
            m_layout_budgets->addLayout(sous_disposition);
        } else if (item->widget() != nullptr) {
            QWidget *widget = item->widget();
            widget->setParent(onglet_budgets);
            m_layout_budgets->addWidget(widget);
            delete item;
        } else {
            delete item;
        }
    }
    onglets->addTab(onglet_budgets, tr("Budgets"));

    m_tab_objectifs = new QWidget(onglets);
    auto *disposition_objectifs = new QVBoxLayout(m_tab_objectifs);
    disposition_objectifs->setContentsMargins(Jetons::Espace::s, Jetons::Espace::s,
                                                Jetons::Espace::s, Jetons::Espace::s);
    auto *entete_objectifs = new QHBoxLayout;
    auto *titre_objectifs = new QLabel(tr("Objectifs d'épargne"), m_tab_objectifs);
    Theme::appliquer_variante(titre_objectifs, QStringLiteral("titreSection"));
    entete_objectifs->addWidget(titre_objectifs);
    entete_objectifs->addStretch(1);
    auto *bouton_nouvel_objectif = new QPushButton(tr("Nouvel objectif"), m_tab_objectifs);
    Composants::habiller_bouton(bouton_nouvel_objectif, Composants::Variante::Principal,
                                Icones::Nom::Ajouter);
    connect(bouton_nouvel_objectif, &QPushButton::clicked, this, &PageBudgets::ajouter_objectif);
    entete_objectifs->addWidget(bouton_nouvel_objectif);
    disposition_objectifs->addLayout(entete_objectifs);
    m_etat_vide_objectifs = new QLabel(
        tr("Aucun objectif d'épargne. Créez-en un pour donner un but à votre épargne."),
        m_tab_objectifs);
    m_etat_vide_objectifs->setWordWrap(true);
    disposition_objectifs->addWidget(m_etat_vide_objectifs);
    auto *defilement_objectifs = new QScrollArea(m_tab_objectifs);
    defilement_objectifs->setWidgetResizable(true);
    defilement_objectifs->setFrameShape(QFrame::NoFrame);
    QWidget *contenu_objectifs = new QWidget(defilement_objectifs);
    m_liste_objectifs = new QVBoxLayout(contenu_objectifs);
    m_liste_objectifs->setContentsMargins(0, 0, 0, 0);
    m_liste_objectifs->setSpacing(Jetons::Espace::s);
    m_liste_objectifs->addStretch(1);
    defilement_objectifs->setWidget(contenu_objectifs);
    disposition_objectifs->addWidget(defilement_objectifs, 1);
    onglets->addTab(m_tab_objectifs, tr("Objectifs"));

    // S15 : gestion des modèles dans la même destination Budgets, sans nouvelle entrée Dock.
    m_tab_recurrences = new QWidget(onglets);
    auto *disposition_recurrences = new QVBoxLayout(m_tab_recurrences);
    disposition_recurrences->setContentsMargins(Jetons::Espace::s, Jetons::Espace::s,
                                                 Jetons::Espace::s, Jetons::Espace::s);
    auto *entete_recurrences = new QHBoxLayout;
    auto *titre_recurrences = new QLabel(tr("Récurrences et échéances"), m_tab_recurrences);
    Theme::appliquer_variante(titre_recurrences, QStringLiteral("titreSection"));
    entete_recurrences->addWidget(titre_recurrences); entete_recurrences->addStretch(1);
    auto *bouton_nouvelle_recurrence = new QPushButton(tr("Nouvelle récurrence"), m_tab_recurrences);
    bouton_nouvelle_recurrence->setObjectName(QStringLiteral("bouton_nouvelle_recurrence"));
    Composants::habiller_bouton(bouton_nouvelle_recurrence, Composants::Variante::Principal,
                                Icones::Nom::Ajouter);
    connect(bouton_nouvelle_recurrence, &QPushButton::clicked, this, &PageBudgets::creer_recurrence);
    entete_recurrences->addWidget(bouton_nouvelle_recurrence);
    disposition_recurrences->addLayout(entete_recurrences);
    m_etat_vide_recurrences = new QLabel(
        tr("Aucune récurrence. Ajoutez votre loyer ou votre salaire pour ne plus les ressaisir."),
        m_tab_recurrences);
    m_etat_vide_recurrences->setWordWrap(true);
    disposition_recurrences->addWidget(m_etat_vide_recurrences);
    m_tableau_recurrences = new QTableWidget(0, 3, m_tab_recurrences);
    m_tableau_recurrences->setObjectName(QStringLiteral("tableau_recurrences"));
    m_tableau_recurrences->setHorizontalHeaderLabels(QStringList() << tr("Modèle") << tr("Prochaine échéance") << tr("État"));
    m_tableau_recurrences->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_tableau_recurrences->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_tableau_recurrences->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_tableau_recurrences->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableau_recurrences->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableau_recurrences->setEditTriggers(QAbstractItemView::NoEditTriggers);
    disposition_recurrences->addWidget(m_tableau_recurrences, 1);
    auto *actions_recurrences = new QHBoxLayout;
    const auto ajouter_action = [this, actions_recurrences](const QString &texte, const QString &nom,
                                                            void (PageBudgets::*slot)()) {
        auto *b = new QPushButton(texte, m_tab_recurrences); b->setObjectName(nom);
        if (nom == QLatin1String("bouton_generer_recurrences")) {
            b->setToolTip(tr("Crée les transactions dont l'échéance est arrivée; les échéances futures ne sont pas générées à l'avance."));
        }
        Composants::habiller_bouton(b, Composants::Variante::Secondaire);
        connect(b, &QPushButton::clicked, this, slot); actions_recurrences->addWidget(b);
    };
    ajouter_action(tr("Générer maintenant"), QStringLiteral("bouton_generer_recurrences"), &PageBudgets::generer_recurrences);
    ajouter_action(tr("Modifier"), QStringLiteral("bouton_modifier_recurrence"), &PageBudgets::modifier_recurrence);
    ajouter_action(tr("Suspendre / reprendre"), QStringLiteral("bouton_basculer_recurrence"), &PageBudgets::basculer_recurrence);
    ajouter_action(tr("Supprimer"), QStringLiteral("bouton_supprimer_recurrence"), &PageBudgets::supprimer_recurrence);
    disposition_recurrences->addLayout(actions_recurrences);
    onglets->addTab(m_tab_recurrences, tr("Récurrences"));
    ancienne_disposition->addWidget(onglets);

    // La période est l'information qui commande tout le tableau : elle se lit en premier.
    Theme::appliquer_variante(m_ui->etiquette_periode, QStringLiteral("etiquetteSecondaire"));
    Theme::appliquer_variante(m_ui->etiquette_vide, QStringLiteral("etiquetteSecondaire"));

    // C8 : le tableau du produit. Mesure du 05/12 (defaut M8U-1) : avec toutes les colonnes en
    // Stretch, le reste de la place etait PARTAGE a parts egales entre « Budget » et
    // « Categories », sans regarder leur contenu — 115 px chacune pour 159 et 255 px necessaires,
    // donc « Budget d… » et « Alimentat… ». Desormais :
    //   - le nom du budget se dimensionne sur son contenu (il est court et ne doit jamais etre
    //     coupe) ;
    //   - la liste des categories se dimensionne aussi sur son contenu : c'est la seule facon de
    //     ne RIEN perdre. Une premiere tentative l'a laissee en Stretch : mesure a 1 100 px, elle
    //     tombait a 53 px pour 255 necessaires, c'est-a-dire pire que le defaut d'origine. Six
    //     colonnes demandent 1 004 px pour un viewport de 802 px : quand le contenu depasse, on
    //     defile horizontalement (le defilement se voit, l'ecrasement se devine) ;
    //   - les nombres gardent leur largeur (sinon « 1 234 567 FCFA » se coupe) ;
    //   - la progression a une largeur fixe, mesuree sur son contenu reel (barre + pourcentage).
    // S8b : depuis que la barre de navigation est en bas, le tableau mesure 1 034 px et non
    // plus 802. Les cinq colonnes de contenu en occupaient 607 et la progression 200 : il
    // restait un trou gris de 227 px a droite, visible sur la capture du 07/12. Les deux
    // colonnes de TEXTE prennent donc l'espace libre (Stretch) ; les nombres gardent leur
    // largeur de contenu, sinon « 1 234 567 FCFA » se coupe. C'est le contraire de la
    // tentative du 05/12, qui avait echoue en 802 px de viewport — a 1 034 px, elle tient.
    QHeaderView *entetes = m_ui->tableau_budgets->horizontalHeader();
    entetes->setSectionResizeMode(COL_NOM, QHeaderView::Stretch);
    entetes->setSectionResizeMode(COL_CATEGORIES, QHeaderView::Stretch);
    entetes->setSectionResizeMode(COL_DEPENSE, QHeaderView::ResizeToContents);
    entetes->setSectionResizeMode(COL_PLAFOND, QHeaderView::ResizeToContents);
    entetes->setSectionResizeMode(COL_RESTE, QHeaderView::ResizeToContents);
    entetes->setSectionResizeMode(COL_PROGRESSION, QHeaderView::Fixed);
    m_ui->tableau_budgets->setColumnWidth(COL_PROGRESSION, LARGEUR_PROGRESSION);

    // Critere 8 (correctif du 05/12) : par defaut, Tab reste DANS un tableau Qt et passe de
    // cellule en cellule — les boutons places sous le tableau devenaient inatteignables au
    // clavier (mesure : « Nouveau budget » jamais focalise). Les fleches continuent de circuler
    // dans les cellules ; Tab rend le focus a la page.
    m_ui->tableau_budgets->setTabKeyNavigation(false);

    // Six colonnes a 1 100 px ne tiennent pas : quand le contenu depasse, on defile plutot que
    // d'ecraser les colonnes de texte (le defilement se voit, l'ecrasement se devine).
    m_ui->tableau_budgets->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);

    // C5 : le retour d'action se place sous l'en-tete de periode, la ou l'oeil revient apres
    // un clic. Il s'efface seul : aucun « OK » a cliquer.
    m_message = new MessageAction(this);
    m_layout_budgets->insertWidget(1, m_message);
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
    // Correctif du 10/12 : meme geste que sur les autres listes (clic dans le vide, Echap).
    Composants::permettre_deselection(m_ui->tableau_budgets);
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
    if (m_service_epargne != nullptr) {
        connect(m_service_epargne, &ServiceEpargne::objectifs_modifies, this,
                &PageBudgets::recharger_objectifs);
        connect(m_service_donnees, &ServiceDonnees::donnees_reinitialisees, this,
                &PageBudgets::recharger_objectifs);
    }

    recharger();
    recharger_objectifs();
    recharger_recurrences();
}

void PageBudgets::installer_recurrences(ServiceRecurrence *service)
{
    m_service_recurrence = service;
    if (service != nullptr) {
        connect(service, &ServiceRecurrence::recurrences_modifiees, this, &PageBudgets::recharger_recurrences);
        connect(m_service_donnees, &ServiceDonnees::donnees_reinitialisees, this, &PageBudgets::recharger_recurrences);
        connect(m_service_compte, &ServiceCompte::comptes_modifies, this, &PageBudgets::recharger_recurrences);
        connect(m_service_categorie, &ServiceCategorie::categories_modifiees, this, &PageBudgets::recharger_recurrences);
    }
    recharger_recurrences();
}

void PageBudgets::recharger_recurrences()
{
    if (!m_tableau_recurrences) return;
    m_tableau_recurrences->setRowCount(0);
    const QList<Recurrence> modeles = m_service_recurrence ? m_service_recurrence->lister() : QList<Recurrence>();
    m_etat_vide_recurrences->setVisible(modeles.isEmpty());
    m_tableau_recurrences->setVisible(!modeles.isEmpty());
    for (const Recurrence &r : modeles) {
        const int ligne = m_tableau_recurrences->rowCount(); m_tableau_recurrences->insertRow(ligne);
        auto *nom = new QTableWidgetItem(r.nom + (r.periode == PeriodeRecurrence::Mensuelle
            ? tr(" · mensuel") : tr(" · hebdomadaire")));
        nom->setData(Qt::UserRole, r.id); m_tableau_recurrences->setItem(ligne, 0, nom);
        const QDate prochaine = m_service_recurrence->prochaine_echeance(r.id);
        m_tableau_recurrences->setItem(ligne, 1, new QTableWidgetItem(prochaine.isValid()
            ? prochaine.toString(QStringLiteral("dd/MM/yyyy")) : tr("Terminée")));
        m_tableau_recurrences->setItem(ligne, 2, new QTableWidgetItem(r.actif ? tr("Active") : tr("Suspendue")));
    }
}

void PageBudgets::creer_recurrence()
{
    if (!m_service_recurrence) return;
    DialogueRecurrence d(m_service_compte, m_service_categorie, Recurrence(), this);
    if (d.exec() != QDialog::Accepted) return;
    const Resultat r = m_service_recurrence->creer(d.recurrence());
    if (!r.est_succes()) QMessageBox::warning(this, tr("Récurrence non enregistrée"), r.message());
}

void PageBudgets::modifier_recurrence()
{
    if (!m_service_recurrence || !m_tableau_recurrences->currentItem()) return;
    const int id = m_tableau_recurrences->item(m_tableau_recurrences->currentRow(), 0)->data(Qt::UserRole).toInt();
    Recurrence r = m_service_recurrence->trouver(id); if (r.id == 0) return;
    DialogueRecurrence d(m_service_compte, m_service_categorie, r, this);
    if (d.exec() != QDialog::Accepted) return;
    Recurrence modifiee = d.recurrence(); modifiee.id = id;
    const Resultat resultat = m_service_recurrence->modifier(modifiee);
    if (!resultat.est_succes()) QMessageBox::warning(this, tr("Modification impossible"), resultat.message());
}

void PageBudgets::basculer_recurrence()
{
    if (!m_service_recurrence || !m_tableau_recurrences->currentItem()) return;
    const int id = m_tableau_recurrences->item(m_tableau_recurrences->currentRow(), 0)->data(Qt::UserRole).toInt();
    const Recurrence r = m_service_recurrence->trouver(id);
    const Resultat resultat = m_service_recurrence->definir_active(id, !r.actif);
    if (!resultat.est_succes()) QMessageBox::warning(this, tr("État inchangé"), resultat.message());
}

void PageBudgets::supprimer_recurrence()
{
    if (!m_service_recurrence || !m_tableau_recurrences->currentItem()) return;
    const int id = m_tableau_recurrences->item(m_tableau_recurrences->currentRow(), 0)->data(Qt::UserRole).toInt();
    const Recurrence r = m_service_recurrence->trouver(id);
    if (QMessageBox::question(this, tr("Supprimer la récurrence"),
            tr("Supprimer « %1 » ? Les transactions déjà générées seront conservées.").arg(r.nom)) != QMessageBox::Yes) return;
    const Resultat resultat = m_service_recurrence->supprimer(id);
    if (!resultat.est_succes()) QMessageBox::warning(this, tr("Suppression impossible"), resultat.message());
}

void PageBudgets::generer_recurrences()
{
    if (!m_service_recurrence) {
        QMessageBox::warning(this, tr("Génération indisponible"),
                             tr("Le service des récurrences n'est pas disponible."));
        return;
    }
    const int dues = m_service_recurrence->compter_dues();
    bool confirme = false;
    if (dues > 3) {
        confirme = QMessageBox::question(this, tr("Rattrapage des échéances"),
            tr("%1 échéances sont dues. Les générer toutes en une fois ?").arg(dues)) == QMessageBox::Yes;
        if (!confirme) return;
    }
    const Resultat resultat = m_service_recurrence->generer_echeances(QDate::currentDate(), confirme);
    if (!resultat.est_succes()) {
        QMessageBox::warning(this, tr("Génération impossible"), resultat.message());
    } else if (resultat.id_cree() > 0) {
        QMessageBox::information(this, tr("Échéances générées"),
            tr("%1 transaction(s) créée(s).").arg(resultat.id_cree()));
    } else {
        QMessageBox::information(this, tr("Aucune échéance à générer"),
            tr("Aucune occurrence n'est échue aujourd'hui : aucune transaction n'a été créée. "
               "Les modèles récurrents restent actifs; une échéance future n'est pas générée en avance."));
    }
}

PageBudgets::~PageBudgets()
{
    delete m_ui;
}

int PageBudgets::id_selectionne() const
{
    const int ligne = m_ui->tableau_budgets->currentRow();
    if (ligne < 0 || m_ui->tableau_budgets->selectedItems().isEmpty()) {
        return 0;
    }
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
    m_ui->etiquette_periode->setText(
        tr("Période en cours : du %1 au %2")
            .arg(format_date(periode.debut()), format_date(periode.fin())));

    QHash<int, QString> noms_categories;
    const QList<Categorie> categories = m_service_categorie->lister();
    for (const Categorie &categorie : categories) {
        noms_categories.insert(categorie.id, categorie.nom);
    }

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
            if (noms_categories.contains(id)) {
                noms.append(noms_categories.value(id));
            }
        }

        QTableWidgetItem *nom = Composants::cellule(budget.nom);
        nom->setData(Qt::UserRole, budget.id);
        tableau->setItem(ligne, COL_NOM, nom);
        // La liste des categories peut etre longue : sa colonne cede la place en premier, donc
        // elle peut etre rognee a l'affichage. Le texte ENTIER reste accessible par une infobulle
        // — une colonne secondaire peut s'abreger, a condition de ne rien perdre (defaut M8U-1).
        const QString liste_categories = noms.join(QStringLiteral(", "));
        QTableWidgetItem *cellule_categories = Composants::cellule(liste_categories);
        cellule_categories->setToolTip(liste_categories);
        tableau->setItem(ligne, COL_CATEGORIES, cellule_categories);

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
        // Defaut M8U-2 (mesure du 05/12) : le pourcentage etait dessine DANS la barre ; des que
        // le remplissage passait sous le texte, les dizaines disparaissaient (« 47 % » s'affichait
        // « 7 % »). Le texte sort donc de la barre : une barre muette et une etiquette a cote,
        // chacune avec sa place. Plus aucun chevauchement possible, quelle que soit la valeur.
        const int pourcentage = progression.pourcentage();
        auto *conteneur = new QWidget();
        auto *disposition = new QHBoxLayout(conteneur);
        disposition->setContentsMargins(0, 0, 0, 0);
        disposition->setSpacing(Jetons::Espace::s);

        QProgressBar *barre = new QProgressBar(conteneur);
        barre->setRange(0, 100);
        barre->setValue(qMin(pourcentage, 100));
        barre->setTextVisible(false); // le texte est a cote, pas dessus
        // La couleur du remplissage vient de la feuille globale : trois variantes, une par
        // etat. Une feuille locale aurait fige la teinte du moment (theme sombre casse).
        Theme::appliquer_variante(barre, progression.est_depasse()
                                             ? QStringLiteral("barreDepassee")
                                             : (pourcentage >= SEUIL_ALERTE
                                                    ? QStringLiteral("barreAvertissement")
                                                    : QStringLiteral("barrePositive")));

        // L'etiquette dit la verite (113 % reste 113 %) et porte « depasse » : la couleur seule
        // ne suffit pas a un daltonien.
        auto *etiquette = new QLabel(progression.est_depasse()
                                         ? tr("%1 % — dépassé").arg(pourcentage)
                                         : tr("%1 %").arg(pourcentage),
                                     conteneur);
        Theme::appliquer_variante(etiquette, progression.est_depasse()
                                                 ? QStringLiteral("etiquetteErreur")
                                                 : QStringLiteral("etiquetteSecondaire"));

        // La barre peut se reduire, l'etiquette NON : son texte est la donnee (« 118 % —
        // depasse »), une etiquette rognee afficherait un chiffre faux. Mesure du 05/12 : sans
        // ces deux lignes, l'etiquette tombait a 84 px pour 116 necessaires.
        barre->setMinimumWidth(40);
        etiquette->setMinimumWidth(etiquette->sizeHint().width());

        disposition->addWidget(barre, 1);
        disposition->addWidget(etiquette);
        tableau->setCellWidget(ligne, COL_PROGRESSION, conteneur);

        if (budget.id == id_a_reselectionner) {
            ligne_a_selectionner = ligne;
        }
    }

    if (ligne_a_selectionner >= 0) {
        tableau->selectRow(ligne_a_selectionner);
    }
    tableau->blockSignals(etait_bloque);

    // R01 : sans budget, on montre l'invitation et pas un tableau vide, qui ressemble a une
    // erreur de chargement.
    const bool vide = progressions.isEmpty();
    tableau->setVisible(!vide);
    m_ui->etiquette_vide->setVisible(vide);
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
    if (dialogue.exec() == QDialog::Accepted) {
        m_message->afficher(tr("Le budget « %1 » a été créé.").arg(dialogue.nom_enregistre()));
    }
}

void PageBudgets::modifier()
{
    const int id = id_selectionne();
    if (id == 0) {
        return;
    }

    // On relit le budget depuis le service plutot que depuis le tableau : le tableau n'affiche
    // que les NOMS des categories, pas leurs identifiants.
    const QList<Budget> budgets = m_service_budget->lister();
    for (const Budget &budget : budgets) {
        if (budget.id == id) {
            DialogueBudget dialogue(m_service_budget, m_service_categorie, budget, this);
            if (dialogue.exec() == QDialog::Accepted) {
                m_message->afficher(
                    tr("Le budget « %1 » a été enregistré.").arg(dialogue.nom_enregistre()));
            }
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
    if (id == 0) {
        return;
    }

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

void PageBudgets::ajouter_objectif()
{
    if (m_service_epargne == nullptr) {
        Composants::informer(this, tr("Service indisponible"),
                             tr("La gestion des objectifs d’épargne n’est pas initialisée."));
        return;
    }
    DialogueObjectif dialogue(m_service_epargne, m_service_transaction, this);
    dialogue.exec();
}

void PageBudgets::modifier_objectif(int id)
{
    if (m_service_epargne == nullptr) return;
    const ObjectifEpargne objectif = m_service_epargne->trouver(id);
    if (objectif.id == 0) {
        recharger_objectifs();
        Composants::informer(this, tr("Objectif introuvable"),
                             tr("Cet objectif n’existe plus. La liste a été actualisée."));
        return;
    }
    DialogueObjectif dialogue(m_service_epargne, m_service_transaction, objectif, this);
    dialogue.exec();
}

void PageBudgets::ajouter_versement_objectif(int id)
{
    if (m_service_epargne == nullptr) return;
    const ObjectifEpargne objectif = m_service_epargne->trouver(id);
    if (objectif.id == 0) return;
    DialogueVersement dialogue(m_service_epargne, m_service_transaction, id, objectif.nom, this);
    dialogue.exec();
}

void PageBudgets::basculer_cloture_objectif(int id)
{
    if (m_service_epargne == nullptr) return;
    const ObjectifEpargne objectif = m_service_epargne->trouver(id);
    if (objectif.id == 0) return;
    const bool rouvrir = objectif.cloture;
    const QString titre = rouvrir ? tr("Rouvrir l’objectif") : tr("Clôturer l’objectif");
    const QString texte = rouvrir
        ? tr("Rouvrir « %1 » ? Les nouveaux versements seront de nouveau autorisés.").arg(objectif.nom)
        : tr("Clôturer « %1 » ? L’objectif restera consultable, mais les versements seront bloqués.")
              .arg(objectif.nom);
    if (!Composants::confirmer(this, titre, texte, rouvrir ? tr("Rouvrir") : tr("Clôturer"))) return;
    const Resultat resultat = rouvrir ? m_service_epargne->rouvrir(id) : m_service_epargne->cloturer(id);
    if (!resultat.est_succes()) Composants::informer(this, tr("Action impossible"), resultat.message());
}

void PageBudgets::supprimer_objectif(int id)
{
    if (m_service_epargne == nullptr) return;
    const ObjectifEpargne objectif = m_service_epargne->trouver(id);
    if (objectif.id == 0) return;
    if (!Composants::confirmer(this, tr("Supprimer l’objectif"),
            tr("Supprimer « %1 » et ses versements ? Les transactions liées resteront intactes.")
                .arg(objectif.nom), tr("Supprimer"), true)) return;
    const Resultat resultat = m_service_epargne->supprimer(id);
    if (!resultat.est_succes()) Composants::informer(this, tr("Suppression impossible"), resultat.message());
}

void PageBudgets::recharger_objectifs()
{
    if (m_liste_objectifs == nullptr) return;
    while (m_liste_objectifs->count() > 0) {
        QLayoutItem *item = m_liste_objectifs->takeAt(0);
        if (item->widget() != nullptr) item->widget()->deleteLater();
        delete item;
    }
    const QList<ObjectifEpargne> objectifs = m_service_epargne == nullptr
        ? QList<ObjectifEpargne>() : m_service_epargne->lister();
    m_etat_vide_objectifs->setVisible(objectifs.isEmpty());
    if (objectifs.isEmpty()) {
        m_liste_objectifs->addStretch(1);
        return;
    }

    for (const ObjectifEpargne &objectif : objectifs) {
        QFrame *carte = Composants::carte(m_tab_objectifs);
        carte->setObjectName(QStringLiteral("carte"));
        auto *colonne = new QVBoxLayout(carte);
        colonne->setContentsMargins(Jetons::Espace::m, Jetons::Espace::s,
                                    Jetons::Espace::m, Jetons::Espace::s);
        colonne->setSpacing(Jetons::Espace::xs);

        auto *entete = new QHBoxLayout;
        auto *nom = new QLabel(objectif.nom, carte);
        Theme::appliquer_variante(nom, QStringLiteral("titreSection"));
        entete->addWidget(nom);
        entete->addStretch(1);
        const QString etat = objectif.cloture ? tr("Clôturé")
            : objectif.est_atteint() ? tr("Objectif atteint")
            : objectif.progression_pourcent() >= 90 ? tr("Proche de la cible") : tr("En cours");
        auto *etiquette_etat = new QLabel(etat, carte);
        Theme::appliquer_variante(etiquette_etat, QStringLiteral("etiquetteSecondaire"));
        entete->addWidget(etiquette_etat);
        colonne->addLayout(entete);

        auto *montant = new QLabel(
            tr("%1 / %2 — %3 %")
                .arg(formater_montant(objectif.montant_epargne_cents),
                     formater_montant(objectif.montant_cible_cents))
                .arg(objectif.progression_pourcent()), carte);
        montant->setWordWrap(true);
        colonne->addWidget(montant);
        auto *barre = new QProgressBar(carte);
        barre->setRange(0, 100);
        barre->setValue(objectif.progression_pourcent());
        barre->setTextVisible(false);
        barre->setAccessibleName(tr("Progression : %1 pour cent").arg(objectif.progression_pourcent()));
        barre->setFixedHeight(10);
        colonne->addWidget(barre);

        if (objectif.date_echeance.isValid()) {
            colonne->addWidget(new QLabel(tr("Échéance : %1").arg(format_date(objectif.date_echeance)), carte));
        }
        if (!objectif.cloture && !objectif.est_atteint()) {
            const ServiceEpargne::Projection projection = m_service_epargne->projection(
                objectif.id, QDate::currentDate());
            if (projection.disponible) {
                QString ligne = tr("Projection : à ce rythme (%1/mois), le %2")
                    .arg(formater_montant(projection.moyenne_mensuelle_cents),
                         format_date(projection.date_estimee));
                if (projection.apres_echeance) {
                    ligne += tr(" — après l’échéance prévue");
                }
                colonne->addWidget(new QLabel(ligne, carte));
            } else if (objectif.montant_epargne_cents == 0) {
                colonne->addWidget(new QLabel(tr("Aucun versement enregistré ; projection indisponible."), carte));
            } else {
                colonne->addWidget(new QLabel(tr("Projection disponible après deux versements récents."), carte));
            }
        }

        auto *actions = new QHBoxLayout;
        auto *modifier = new QPushButton(tr("Modifier"), carte);
        auto *verser = new QPushButton(tr("Versement"), carte);
        auto *cloturer = new QPushButton(objectif.cloture ? tr("Rouvrir") : tr("Clôturer"), carte);
        auto *supprimer = new QPushButton(tr("Supprimer"), carte);
        Composants::habiller_bouton(modifier, Composants::Variante::Secondaire, Icones::Nom::Modifier);
        Composants::habiller_bouton(verser, Composants::Variante::Principal, Icones::Nom::Ajouter);
        Composants::habiller_bouton(cloturer, Composants::Variante::Secondaire);
        Composants::habiller_bouton(supprimer, Composants::Variante::Danger, Icones::Nom::Supprimer);
        verser->setEnabled(!objectif.cloture);
        const int objectif_id = objectif.id;
        connect(modifier, &QPushButton::clicked, this, [this, objectif_id]() { modifier_objectif(objectif_id); });
        connect(verser, &QPushButton::clicked, this, [this, objectif_id]() { ajouter_versement_objectif(objectif_id); });
        connect(cloturer, &QPushButton::clicked, this, [this, objectif_id]() { basculer_cloture_objectif(objectif_id); });
        connect(supprimer, &QPushButton::clicked, this, [this, objectif_id]() { supprimer_objectif(objectif_id); });
        actions->addWidget(modifier);
        actions->addWidget(verser);
        actions->addWidget(cloturer);
        actions->addWidget(supprimer);
        colonne->addLayout(actions);
        m_liste_objectifs->addWidget(carte);
    }
    m_liste_objectifs->addStretch(1);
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
    recharger_objectifs();
}

void PageBudgets::effacer_filtres()
{
    // Cette page n'a pas de filtre : le geste n'a rien a faire.
}
