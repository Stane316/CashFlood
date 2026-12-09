// ----------------------------------------------------------------------------
// page_categories.cpp
// Role : implementation de page_categories.h.
// Module : M3 (categories), etapes U1 a U6   Auteur : Stane   Date : 03/12/2026
// ----------------------------------------------------------------------------
#include "page_categories.h"
#include "ui_page_categories.h"

#include <QHash>
#include <QHeaderView>
#include <QLabel>
#include <QItemSelectionModel>
#include <QPushButton>
#include <QTableView>

#include "core/services/service_categorie.h"
#include "core/services/service_etiquette.h"
#include "ui/composants.h"
#include "ui/dialogues/dialogue_categorie.h"
#include "ui/dialogues/dialogue_etiquettes.h"
#include "ui/dialogues/dialogue_suppression_categorie.h"
#include "ui/icones.h"
#include "ui/jetons.h"
#include "ui/modeles/modele_categories.h"
#include "ui/retours.h"
#include "ui/theme.h"

// S8b : largeurs des deux colonnes de droite, mesurees sur leur en-tete et sur le contenu le
// plus long (« Personnalisée »). Nommees une seule fois (RT-15).
const int LARGEUR_COLONNE_TYPE = 160;
const int LARGEUR_COLONNE_OPERATIONS = 120;

PageCategories::PageCategories(ServiceCategorie *service, QWidget *parent)
    : QWidget(parent)
    , m_ui(new Ui::PageCategories)
    , m_service(service)
    , m_modele(new ModeleCategories(this))
{
    m_ui->setupUi(this);

    m_ui->tableau_categories->setModel(m_modele);
    m_ui->tableau_categories->setFrameShape(QFrame::NoFrame);
    m_ui->tableau_categories->setEditTriggers(QAbstractItemView::NoEditTriggers);
    // Critere 8 (correctif du 05/12) : sans cette ligne, Tab reste dans le tableau et les boutons
    // places a cote ne sont jamais atteignables au clavier (meme defaut que la page Budgets).
    m_ui->tableau_categories->setTabKeyNavigation(false);
    m_ui->tableau_categories->setSelectionMode(QAbstractItemView::SingleSelection);
    m_ui->tableau_categories->setSelectionBehavior(QAbstractItemView::SelectRows);
    // Correctif du 10/12 : une categorie cliquee par erreur ne se deselectionnait plus. Le
    // clic dans la partie vide du tableau et Echap effacent maintenant la selection, donc les
    // boutons Renommer / Supprimer se desactivent — mesure sur la page avant/apres.
    Composants::permettre_deselection(m_ui->tableau_categories);
    m_ui->tableau_categories->verticalHeader()->setVisible(false);
    // Le nom prend la place disponible, les deux autres colonnes se règlent sur leur
    // contenu : c'est la colonne qui se lit qui doit s'étirer, pas celle des nombres.
    m_ui->tableau_categories->horizontalHeader()->setSectionResizeMode(
        ModeleCategories::ColonneNom, QHeaderView::Stretch);
    // S8b : les deux colonnes de droite se reglaient sur leur contenu et venaient se coller a
    // la barre de defilement, sans air entre le dernier chiffre et le bord. Elles gardent une
    // largeur fixe, mesuree sur leur en-tete et sur leur contenu le plus long.
    m_ui->tableau_categories->horizontalHeader()->setSectionResizeMode(
        ModeleCategories::ColonneType, QHeaderView::Fixed);
    m_ui->tableau_categories->setColumnWidth(ModeleCategories::ColonneType,
                                             LARGEUR_COLONNE_TYPE);
    m_ui->tableau_categories->horizontalHeader()->setSectionResizeMode(
        ModeleCategories::ColonneOperations, QHeaderView::Fixed);
    m_ui->tableau_categories->setColumnWidth(ModeleCategories::ColonneOperations,
                                             LARGEUR_COLONNE_OPERATIONS);

    Theme::appliquer_variante(m_ui->etiquette_resume, QStringLiteral("etiquetteSecondaire"));
    Theme::appliquer_variante(m_ui->etiquette_aide, QStringLiteral("etiquetteSecondaire"));

    // C5 (lot U-4) : le retour d'action se place au-dessus du tableau, la ou l'oeil revient
    // apres un clic. Il s'efface seul : aucun « OK » a cliquer.
    m_message = new MessageAction(this);
    m_ui->disposition_principale->insertWidget(2, m_message);
    m_message->setVisible(false);

    // C2 : les cinq boutons passent par le composant commun, comme sur les autres pages.
    Composants::habiller_bouton(m_ui->bouton_ajouter, Composants::Variante::Principal,
                                Icones::Nom::Ajouter);
    Composants::habiller_bouton(m_ui->bouton_renommer, Composants::Variante::Secondaire,
                                Icones::Nom::Modifier);
    Composants::habiller_bouton(m_ui->bouton_supprimer, Composants::Variante::Danger,
                                Icones::Nom::Supprimer);
    Composants::habiller_bouton(m_ui->bouton_monter, Composants::Variante::Secondaire,
                                Icones::Nom::Monter);
    Composants::habiller_bouton(m_ui->bouton_descendre, Composants::Variante::Secondaire,
                                Icones::Nom::Descendre);

    connect(m_ui->bouton_ajouter, &QPushButton::clicked, this, &PageCategories::ajouter);
    connect(m_ui->bouton_renommer, &QPushButton::clicked, this,
            &PageCategories::renommer_selection);
    connect(m_ui->bouton_supprimer, &QPushButton::clicked, this,
            &PageCategories::supprimer_selection);
    connect(m_ui->bouton_monter, &QPushButton::clicked, this, &PageCategories::monter);
    connect(m_ui->bouton_descendre, &QPushButton::clicked, this, &PageCategories::descendre);

    connect(m_ui->tableau_categories->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &PageCategories::mise_a_jour_boutons);
    // Double-clic = renommer, le geste attendu sur une liste (meme choix que la page Comptes).
    connect(m_ui->tableau_categories, &QTableView::doubleClicked, this,
            &PageCategories::renommer_selection);

    // Le service previent quand quelque chose a change : la page se redessine d'elle-meme,
    // y compris quand le changement vient de la page des operations.
    connect(m_service, &ServiceCategorie::categories_modifiees, this, &PageCategories::rafraichir);

    rafraichir();
}

PageCategories::~PageCategories()
{
    delete m_ui;
}

void PageCategories::installer_etiquettes(ServiceEtiquette *service)
{
    if (service == nullptr || m_bouton_etiquettes != nullptr) {
        return;   // idempotente, comme installer_bouton_filtres de la barre de filtres
    }
    m_etiquettes = service;

    // Le bouton entre dans la rangee d'actions existante, a GAUCHE de l'espace qui precede
    // « Monter / Descendre » : il se lit avec les gestes de la page, sans en ajouter un.
    // Il ne prend aucun pixel de hauteur, et le .ui n'est pas modifie.
    m_bouton_etiquettes = new QPushButton(tr("Étiquettes…"), this);
    m_bouton_etiquettes->setObjectName(QStringLiteral("bouton_etiquettes"));
    Composants::habiller_bouton(m_bouton_etiquettes, Composants::Variante::Secondaire,
                                Icones::Nom::Modifier);
    m_bouton_etiquettes->setToolTip(
        tr("Gérer les étiquettes : un second classement des opérations, indépendant des "
           "catégories."));
    m_bouton_etiquettes->setAccessibleName(tr("Gérer les étiquettes"));
    const int position = m_ui->disposition_actions->indexOf(m_ui->espace_avant_ordre);
    m_ui->disposition_actions->insertWidget(position >= 0 ? position
                                                          : m_ui->disposition_actions->count(),
                                            m_bouton_etiquettes);
    connect(m_bouton_etiquettes, &QPushButton::clicked, this, &PageCategories::gerer_etiquettes);
    connect(service, &ServiceEtiquette::etiquettes_modifiees, this, &PageCategories::rafraichir);
}

void PageCategories::gerer_etiquettes()
{
    if (m_etiquettes == nullptr) {
        return;
    }
    DialogueEtiquettes dialogue(m_etiquettes, this);
    dialogue.exec();
    // Les etiquettes ne changent rien aux categories : rafraichir() n'est utile que pour le
    // resume. On l'appelle quand meme -- il ne coute rien et il remet la selection d'aplomb.
    rafraichir();
}

void PageCategories::rafraichir()
{
    const int precedent = identifiant_selectionne();

    const QList<Categorie> categories = m_service->lister();
    QHash<int, int> nombres;
    int personnalisees = 0;
    for (const Categorie &categorie : categories) {
        nombres.insert(categorie.id, m_service->nombre_transactions(categorie.id));
        if (!categorie.est_systeme) {
            ++personnalisees;
        }
    }

    m_modele->definir(categories, nombres);

    // « 9 catégories · 1 système · 3 personnalisées » : un resume qui se verifie d'un coup
    // d'oeil quand on ajoute ou supprime (recette R2 de la fiche M3).
    m_ui->etiquette_resume->setText(
        tr("%1 catégories · %2 personnalisées · 1 système")
            .arg(categories.size())
            .arg(personnalisees));

    // On retrouve la ligne d'avant : renommer ou deplacer ne doit pas faire perdre la
    // selection, sinon l'utilisateur ne sait plus ce qu'il vient de changer.
    selectionner_id(precedent);
    mise_a_jour_boutons();
}

int PageCategories::ligne_selectionnee() const
{
    const QModelIndexList lignes = m_ui->tableau_categories->selectionModel()->selectedRows();
    if (lignes.isEmpty()) {
        return -1;
    }
    return lignes.first().row();
}

int PageCategories::identifiant_selectionne() const
{
    const int ligne = ligne_selectionnee();
    if (ligne < 0) {
        return 0;
    }
    return m_modele->categorie_a(ligne).id;
}

void PageCategories::selectionner_id(int id)
{
    const int ligne = m_modele->ligne_de_id(id);
    if (ligne < 0) {
        m_ui->tableau_categories->clearSelection();
        return;
    }

    const QModelIndex index = m_modele->index(ligne, ModeleCategories::ColonneNom);
    m_ui->tableau_categories->selectionModel()->setCurrentIndex(
        index, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
}

void PageCategories::mise_a_jour_boutons()
{
    const int ligne = ligne_selectionnee();
    const Categorie categorie = ligne >= 0 ? m_modele->categorie_a(ligne) : Categorie();
    const bool quelque_chose = categorie.id != 0;
    // « Divers » est protegee (fiche M3, recette R4) : renommer, supprimer et deplacer sont
    // grises — et le service refuse quand meme, l'interface n'est pas la garde.
    const bool modifiable = quelque_chose && !categorie.est_systeme;

    m_ui->bouton_renommer->setEnabled(modifiable);
    m_ui->bouton_supprimer->setEnabled(modifiable);

    // Monter et descendre ne s'activent qu'aux extremites ou il reste quelque chose a faire :
    // un bouton actif qui ne fait rien est un piege.
    int personnalisees = 0;
    for (int i = 0; i < m_modele->rowCount(); ++i) {
        if (!m_modele->categorie_a(i).est_systeme) {
            ++personnalisees;
        }
    }
    int rang = -1;
    int rang_dans_personnalisees = -1;
    for (int i = 0; i < m_modele->rowCount(); ++i) {
        const Categorie vue = m_modele->categorie_a(i);
        if (vue.est_systeme) {
            continue;
        }
        ++rang;
        if (vue.id == categorie.id) {
            rang_dans_personnalisees = rang;
        }
    }

    m_ui->bouton_monter->setEnabled(modifiable && rang_dans_personnalisees > 0);
    m_ui->bouton_descendre->setEnabled(modifiable && rang_dans_personnalisees >= 0
                                       && rang_dans_personnalisees < personnalisees - 1);
}

void PageCategories::ajouter()
{
    DialogueCategorie dialogue(m_service, Categorie(), this);
    if (dialogue.exec() != QDialog::Accepted) {
        return;
    }

    // Le service a deja emis son signal : la liste est a jour. On annonce seulement le geste,
    // avec le nom que le dialogue a fait enregistrer.
    m_message->afficher(tr("Catégorie « %1 » créée.").arg(dialogue.nom_enregistre()));
}

void PageCategories::renommer_selection()
{
    const int id = identifiant_selectionne();
    if (id == 0) {
        return;
    }

    const int ligne = ligne_selectionnee();
    const Categorie existante = m_modele->categorie_a(ligne);

    DialogueCategorie dialogue(m_service, existante, this);
    if (dialogue.exec() != QDialog::Accepted) {
        return;
    }

    m_message->afficher(tr("Catégorie « %1 » renommée.").arg(dialogue.nom_enregistre()));
}

void PageCategories::supprimer_selection()
{
    const int id = identifiant_selectionne();
    if (id == 0) {
        return;
    }

    const Categorie categorie = m_modele->categorie_a(ligne_selectionnee());

    // Le nombre vient du service, pas du tableau : le tableau affiche ce que le service a dit,
    // mais c'est la suppression qui compte le nombre reel au moment du geste.
    DialogueSuppressionCategorie dialogue(m_service, categorie,
                                          m_service->nombre_transactions(id), this);
    if (dialogue.exec() != QDialog::Accepted) {
        return;
    }

    m_message->afficher(tr("Catégorie « %1 » supprimée. Ses opérations sont dans « Divers ».")
                            .arg(categorie.nom));
}

void PageCategories::monter()
{
    const int id = identifiant_selectionne();
    if (id == 0) {
        return;
    }

    const Resultat resultat = m_service->deplacer(id, ServiceCategorie::Sens::monter);
    if (!resultat.est_succes()) {
        m_message->afficher(resultat.message(), MessageAction::Type::Erreur);
        return;
    }
    // Le signal du service a redessine la liste ; on remet la selection sur la meme categorie.
    selectionner_id(id);
}

void PageCategories::descendre()
{
    const int id = identifiant_selectionne();
    if (id == 0) {
        return;
    }

    const Resultat resultat = m_service->deplacer(id, ServiceCategorie::Sens::descendre);
    if (!resultat.est_succes()) {
        m_message->afficher(resultat.message(), MessageAction::Type::Erreur);
        return;
    }
    selectionner_id(id);
}
void PageCategories::action_principale()
{
    ajouter();
}

void PageCategories::supprimer_ligne()
{
    supprimer_selection();
}

void PageCategories::rafraichir_affichage()
{
    rafraichir();
}

void PageCategories::effacer_filtres()
{
    // Cette page n'a pas de filtre : le geste n'a rien a faire.
}
