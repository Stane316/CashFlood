// ----------------------------------------------------------------------------
// page_transactions.cpp
// Role : implementation de page_transactions.h.
// Module : M4 (transactions), fiche etapes U1 a U6   Auteur : Stane   Date : 03/12/2026
// ----------------------------------------------------------------------------
#include "page_transactions.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QShortcut>
#include "core/modele/analyseur_saisie.h"
#include "ui/widgets/dialogue_saisie_rapide.h"
#include <QTableView>
#include <QTimer>
#include <QVBoxLayout>

#include "core/formatage_montant.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "core/services/service_etiquette.h"
#include "core/services/service_recurrence.h"
#include "core/services/service_transaction.h"
#include "ui/composants.h"
#include "ui/delegues/delegue_etiquettes.h"
#include "ui/dialogues/dialogue_transaction.h"
#include "ui/icones.h"
#include "ui/jetons.h"
#include "ui/modeles/modele_transactions.h"
#include "ui/modeles/proxy_transactions.h"
#include "ui/retours.h"
#include "ui/theme.h"
#include "ui/widgets/barre_filtres.h"

namespace {
// Sprint 08 : largeur de la colonne des etiquettes. Mesuree sur deux puces courtes
// (« #maison », « #projet ») a la police du produit, plus la marge de la cellule.
const int LARGEUR_COLONNE_ETIQUETTES = 200;
}  // namespace

PageTransactions::PageTransactions(ServiceTransaction *service,
                                   ServiceCompte *serviceComptes,
                                   ServiceCategorie *serviceCategories,
                                   QWidget *parent,
                                   ServiceEtiquette *serviceEtiquettes)
    : QWidget(parent)
    , m_service(service)
    , m_service_comptes(serviceComptes)
    , m_service_categories(serviceCategories)
    , m_service_etiquettes(serviceEtiquettes)
{
    auto *disposition = new QVBoxLayout(this);
    disposition->setContentsMargins(0, 0, 0, 0);
    // S8b : 12 px entre deux blocs, pas 16. C'est peu, mais multiplie par quatre blocs, c'est
    // 12 px rendus au tableau — et c'est la difference entre trois lignes et quatre a 720 px.
    // SPRINT 04 : 8 px. Mesure du 10/12 a 960 x 600 : la page demandait 364 px pour 341 et
    // son tableau depassait de 11 px sous le bord (le bas de la vue etait coupe). Trois
    // espaces de 8 au lieu de 12 rendent 12 px : la page tient, et le tableau garde ses
    // trois lignes entieres dans la plus petite fenetre permise.
    disposition->setSpacing(Jetons::Espace::s);

    // --- Resume : quatre nombres, en blocs separes -------------------------
    auto *carte_resume = Composants::carte(this);
    auto *disposition_resume = new QHBoxLayout(carte_resume);
    // 73 px de haut pour quatre nombres : la carte passe a 12 / 8 de marge interieure.
    disposition_resume->setContentsMargins(Jetons::Espace::l, Jetons::Espace::s,
                                           Jetons::Espace::l, Jetons::Espace::s);
    disposition_resume->setSpacing(Jetons::Espace::xxl);
    disposition_resume->addWidget(creer_bloc_resume(tr("Opérations"), m_nombre));
    disposition_resume->addWidget(creer_bloc_resume(tr("Revenus"), m_revenus));
    disposition_resume->addWidget(creer_bloc_resume(tr("Dépenses"), m_depenses));
    // D-SOLDE (validee par Stane le 10/12) : ce chiffre est « revenus - depenses de la
    // selection », pas le solde des comptes. Il s'appelle desormais « Flux net » : deux
    // nombres differents ne doivent pas porter le meme nom d'un ecran a l'autre.
    disposition_resume->addWidget(creer_bloc_resume(tr("Flux net"), m_solde));
    disposition_resume->addStretch(1);
    disposition->addWidget(carte_resume);

    // --- La barre de filtres (maquette M6, branchee ici) -------------------
    // Sprint 08 : le critere « Etiquette » de la barre a besoin du service des etiquettes.
    m_barre_filtres = new BarreFiltres(m_service_comptes, m_service_categories, this,
                                       m_service_etiquettes);
    // Sprint 03 : les trois lignes de criteres se replient derriere « Filtres · N ». La page
    // l'installe une fois ; la barre reste la meme tant que la page vit, donc l'etat ouvert
    // ou ferme survit a un changement de page (la pile garde ses pages en memoire).
    m_barre_filtres->installer_bouton_filtres();
    disposition->addWidget(m_barre_filtres);

    // --- Barre d'actions (fiche M4, maquette 1) ---------------------------
    auto *barre_actions = new QHBoxLayout();
    barre_actions->setSpacing(Jetons::Espace::s);

    m_bouton_ajouter = new QPushButton(tr("Ajouter"), this);
    Composants::habiller_bouton(m_bouton_ajouter, Composants::Variante::Principal,
                                Icones::Nom::Ajouter);
    m_bouton_modifier = new QPushButton(tr("Modifier"), this);
    Composants::habiller_bouton(m_bouton_modifier, Composants::Variante::Secondaire,
                                Icones::Nom::Modifier);
    m_bouton_supprimer = new QPushButton(tr("Supprimer"), this);
    Composants::habiller_bouton(m_bouton_supprimer, Composants::Variante::Danger,
                                Icones::Nom::Supprimer);

    auto *rapide = new QPushButton(tr("Saisie rapide…"), this);
    rapide->setObjectName(QStringLiteral("bouton_saisie_rapide"));
    Composants::habiller_bouton(rapide, Composants::Variante::Secondaire);
    connect(rapide, &QPushButton::clicked, this, &PageTransactions::saisie_rapide);
    auto *raccourci = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Alt+R")), this);
    raccourci->setContext(Qt::WidgetWithChildrenShortcut);
    raccourci->setObjectName(QStringLiteral("raccourci_saisie_rapide"));
    connect(raccourci, &QShortcut::activated, this, &PageTransactions::saisie_rapide);
    barre_actions->addWidget(m_bouton_ajouter);
    barre_actions->addWidget(rapide);
    barre_actions->addWidget(m_bouton_modifier);
    barre_actions->addWidget(m_bouton_supprimer);
    barre_actions->addStretch(1);
    // Le compte des operations affichees vivait dans la barre de filtres, sur sa propre
    // ligne : il tient ici, a droite des boutons, et rend 23 px au tableau. Il garde son nom
    // d'objet, donc le pilote et la recette continuent de le lire au meme endroit.
    m_etiquette_echeances = new QLabel(this);
    m_etiquette_echeances->setObjectName(QStringLiteral("etiquette_echeances"));
    Theme::appliquer_variante(m_etiquette_echeances, QStringLiteral("etiquetteSecondaire"));
    barre_actions->addWidget(m_etiquette_echeances);
    m_resume = new QLabel(this);
    m_resume->setObjectName(QStringLiteral("etiquette_resume"));
    Theme::appliquer_variante(m_resume, QStringLiteral("etiquetteSecondaire"));
    barre_actions->addWidget(m_resume);
    disposition->addLayout(barre_actions);

    // --- Le tableau : modele + proxy (fiche M4, 2.4) -----------------------
    m_modele = new ModeleTransactions(this);
    m_proxy = new ProxyTransactions(this);
    m_proxy->setSourceModel(m_modele);

    m_vue = Composants::vue_tableau(this);
    m_vue->setModel(m_proxy);
    m_vue->setSortingEnabled(true);
    // Tri initial : la plus recente en haut. Comme le service renvoie deja date
    // decroissante puis identifiant decroissant, et que le tri du proxy est stable, les
    // operations du meme jour restent dans l'ordre du service.
    m_vue->sortByColumn(ModeleTransactions::ColonneDate, Qt::DescendingOrder);
    m_vue->setColumnWidth(ModeleTransactions::ColonneDate, 128);
    m_vue->horizontalHeader()->setSectionResizeMode(ModeleTransactions::ColonneDescription,
                                                    QHeaderView::Stretch);
    m_vue->horizontalHeader()->setSectionResizeMode(ModeleTransactions::ColonneCategorie,
                                                    QHeaderView::ResizeToContents);
    // Sprint 08 (BO-3) : la colonne des etiquettes est peinte par un delegue (puces
    // rectangulaires nommees), et elle n'est jamais rognee : le delegue mesure et replie en
    // « +2 » quand la place manque, l'infobulle donnant les noms complets. Largeur fixe de
    // 200 px : assez pour deux puces courtes, assez peu pour laisser la description respirer
    // a 960 x 600.
    m_vue->setItemDelegateForColumn(ModeleTransactions::ColonneEtiquettes,
                                    new DelegueEtiquettes(m_vue));
    m_vue->horizontalHeader()->setSectionResizeMode(ModeleTransactions::ColonneEtiquettes,
                                                    QHeaderView::Fixed);
    m_vue->setColumnWidth(ModeleTransactions::ColonneEtiquettes, LARGEUR_COLONNE_ETIQUETTES);
    m_vue->horizontalHeader()->setSectionResizeMode(ModeleTransactions::ColonneCompte,
                                                    QHeaderView::ResizeToContents);
    m_vue->horizontalHeader()->setSectionResizeMode(ModeleTransactions::ColonneMontant,
                                                    QHeaderView::Fixed);
    m_vue->setColumnWidth(ModeleTransactions::ColonneMontant, 160);
    // Le tableau garde une hauteur mini de cinq lignes : meme quand la fenetre est courte, il
    // ne se laisse pas ecraser a une seule ligne comme le 07/12 (mesure : 71 px de viewport).
    // Trois lignes garanties, entete comprise : de quoi voir une liste, et surtout de quoi ne
    // JAMAIS retomber a une seule ligne. Pas plus : une hauteur mini superieure a la place
    // disponible ne donne pas un grand tableau, elle fait deborder la page (essaye a 5 lignes
    // le 07/12 : 91 px de tableau passes sous le bord, et trois lignes visibles).
    // SPRINT 04 (cause n° 6) : le plancher etait de trois lignes. A 960 x 600 il ne tenait
    // pas (mesure : 11 px de depassement, le bas de la vue coupe) et forcait la page a
    // deborder. Il passe a DEUX lignes : le tableau ne depasse plus jamais sa page, et la
    // promesse qui compte -- jamais une seule ligne, jamais le retour du 07/12 -- tient
    // toujours. Au-dessus de 720 px de haut, cinq lignes restent visibles (mesure du
    // sprint 03) : ce plancher ne se voit que dans la plus petite fenetre.
    const int hauteur_ligne = m_vue->verticalHeader()->defaultSectionSize();
    const int hauteur_entete = m_vue->horizontalHeader()->sizeHint().height();
    m_vue->setMinimumHeight(hauteur_entete + 2 * hauteur_ligne + 4);
    disposition->addWidget(m_vue, 1);

    // --- Etats vides -------------------------------------------------------
    // Deux situations differentes, deux messages : « il n'y a rien » et « le filtre ne
    // trouve rien » ne se reparent pas de la meme facon (criteres de sortie M8-U).
    auto *etat_vide = new EtatVide(
        tr("Aucune opération pour l'instant"),
        tr("Les dépenses et les revenus que vous enregistrerez apparaîtront ici, du plus "
           "récent au plus ancien, avec leur catégorie et leur compte."),
        tr("Ajouter une opération"), Icones::Nom::Transactions, this);
    m_etat_vide = etat_vide;
    if (auto *bouton = etat_vide->findChild<QPushButton *>()) {
        connect(bouton, &QPushButton::clicked, this, &PageTransactions::ajouter);
    }
    disposition->addWidget(m_etat_vide, 1);

    auto *etat_filtre = new EtatVide(
        tr("Aucune opération ne correspond"),
        tr("Le filtre en cours ne laisse passer aucune opération. Élargissez la période, "
           "changez de compte, ou repartez de la liste complète."),
        tr("Réinitialiser les filtres"), Icones::Nom::Rechercher, this);
    m_etat_filtre = etat_filtre;
    if (auto *bouton = etat_filtre->findChild<QPushButton *>()) {
        connect(bouton, &QPushButton::clicked, this, [this]() {
            m_barre_filtres->reinitialiser();
            appliquer_filtres();
        });
    }
    disposition->addWidget(m_etat_filtre, 1);

    // --- Connexions --------------------------------------------------------
    connect(m_bouton_ajouter, &QPushButton::clicked, this, &PageTransactions::ajouter);
    connect(m_bouton_modifier, &QPushButton::clicked, this, &PageTransactions::modifier_selection);
    connect(m_bouton_supprimer, &QPushButton::clicked, this,
            &PageTransactions::supprimer_selection);
    connect(m_vue->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &PageTransactions::mise_a_jour_boutons);
    // Correctif du 10/12 : meme geste que sur les autres listes (clic dans le vide, Echap).
    Composants::permettre_deselection(m_vue);
    connect(m_vue, &QTableView::doubleClicked, this, [this](const QModelIndex &) {
        modifier_selection();
    });
    connect(m_barre_filtres, &BarreFiltres::filtre_modifie, this,
            &PageTransactions::appliquer_filtres);

    // Le resume que la barre ANNONCE, la page l'AFFICHE, a droite de ses boutons : une seule
    // source de verite, un seul endroit ou le lire a l'ecran.
    connect(m_barre_filtres, &BarreFiltres::resume_change, m_resume, &QLabel::setText);

    // Les TROIS signaux de la fiche M4 etape U6 : une operation change, un compte change
    // (son nom, ou son solde), une categorie change (son nom).
    if (m_service != nullptr) {
        connect(m_service, &ServiceTransaction::transactions_modifiees,
                this, &PageTransactions::rafraichir);
        connect(m_service, &ServiceTransaction::transactions_modifiees, this, [this]() {
            if (m_toast_suppression && !m_service->peut_restaurer()) {
                m_toast_suppression->expirer();
                m_toast_suppression.clear();
            }
        });
    }
    if (m_service_comptes != nullptr) {
        connect(m_service_comptes, &ServiceCompte::comptes_modifies,
                this, &PageTransactions::rafraichir);
    }
    if (m_service_categories != nullptr) {
        connect(m_service_categories, &ServiceCategorie::categories_modifiees,
                this, &PageTransactions::rafraichir);
    }
    // Sprint 08 : renommer une etiquette change le tableau sans redemarrage.
    if (m_service_etiquettes != nullptr) {
        connect(m_service_etiquettes, &ServiceEtiquette::etiquettes_modifiees,
                this, &PageTransactions::rafraichir);
    }

    mise_a_jour_boutons();
    rafraichir();
}

PageTransactions::~PageTransactions() = default;

QWidget *PageTransactions::creer_bloc_resume(const QString &legende, QLabel *&valeur)
{
    auto *bloc = new QWidget(this);
    auto *disposition = new QVBoxLayout(bloc);
    disposition->setContentsMargins(0, 0, 0, 0);
    disposition->setSpacing(Jetons::Espace::xs);

    auto *etiquette = new QLabel(legende, bloc);
    Theme::appliquer_variante(etiquette, QStringLiteral("etiquetteSecondaire"));
    disposition->addWidget(etiquette);

    valeur = new QLabel(bloc);
    valeur->setObjectName(QStringLiteral("valeurResume"));
    valeur->setTextFormat(Qt::PlainText);
    disposition->addWidget(valeur);

    return bloc;
}

void PageTransactions::remplir_modeles()
{
    // Les noms viennent des services, une fois par rechargement : le modele ne fait aucune
    // requete et la vue ne connait que des chaines deja pretes.
    QHash<int, QString> comptes;
    if (m_service_comptes != nullptr) {
        const QList<Compte> liste = m_service_comptes->lister();
        for (const Compte &compte : liste) {
            comptes.insert(compte.id, compte.nom);
        }
    }

    QHash<int, QString> categories;
    // BO-3 (CO-9) : la meme boucle rapporte la pastille que le nom -- une seule lecture du
    // service, donc aucune chance que la couleur et le nom se desynchronisent.
    QHash<int, QString> couleurs_categories;
    if (m_service_categories != nullptr) {
        const QList<Categorie> liste = m_service_categories->lister();
        for (const Categorie &categorie : liste) {
            categories.insert(categorie.id, categorie.nom);
            couleurs_categories.insert(categorie.id, categorie.couleur);
        }
    }

    m_modele->definir_noms_comptes(comptes);
    m_modele->definir_noms_categories(categories);
    m_modele->definir_couleurs_categories(couleurs_categories);

    // Sprint 08 : la table des etiquettes, pour que le modele ecrive « #maison » la ou la
    // transaction ne porte qu'un identifiant. Sans service (tests d'avant), la table reste
    // vide et la colonne n'affiche rien -- ce qui est la verite.
    m_modele->definir_etiquettes(m_service_etiquettes != nullptr
                                     ? m_service_etiquettes->lister()
                                     : QList<Etiquette>());
    QHash<int, QString> noms_recurrences;
    if (m_service_recurrence != nullptr) {
        const QList<Recurrence> recurrences = m_service_recurrence->lister();
        for (const Recurrence &r : recurrences) noms_recurrences.insert(r.id, r.nom);
    }
    m_modele->definir_noms_recurrences(noms_recurrences);
}

QList<Transaction> PageTransactions::transactions_affichees() const
{
    QList<Transaction> operations;
    if (m_modele == nullptr || m_proxy == nullptr) {
        return operations;
    }

    // On lit le PROXY (donc le tri et le filtre d'affichage), puis on repasse par le modele :
    // c'est la meme regle que ligne_source_selectionnee(), et elle evite d'exporter dans un
    // ordre qui n'est pas celui du tableau.
    for (int ligne = 0; ligne < m_proxy->rowCount(); ++ligne) {
        const QModelIndex index = m_proxy->index(ligne, 0);
        const QModelIndex source = m_proxy->mapToSource(index);
        if (!source.isValid()) {
            continue;
        }
        operations.append(m_modele->transaction_a(source.row()));
    }
    return operations;
}

void PageTransactions::installer_recurrences(ServiceRecurrence *service)
{
    m_service_recurrence = service;
    if (service != nullptr) connect(service, &ServiceRecurrence::recurrences_modifiees,
                                    this, &PageTransactions::rafraichir);
    rafraichir();
}

void PageTransactions::rafraichir()
{
    if (m_service == nullptr) {
        m_modele->definir_transactions(QList<Transaction>());
        m_total_base = 0;
        mise_a_jour_resume();
        mise_a_jour_etat_vide();
        if (m_etiquette_echeances) m_etiquette_echeances->clear();
        return;
    }

    // On garde la selection : recharger ne doit pas faire perdre la ligne qu'on regarde.
    const int identifiant = [this]() {
        const int ligne = ligne_source_selectionnee();
        return ligne >= 0 && ligne < m_modele->rowCount() ? m_modele->transaction_a(ligne).id : 0;
    }();

    remplir_modeles();

    // DEF-FILTRES-01 : la barre de filtres lit les comptes et les categories au moment ou on
    // la construit. Sans cette ligne, une categorie creee ou renommee apres le demarrage
    // n'apparait dans sa liste qu'apres une relance (R-10, R-11, R-17 : FAIL).
    // rafraichir_listes() est idempotente et conserve les identifiants choisis ; elle ne les
    // invente pas : si la ligne selectionnee a disparu, elle retombe sur « toutes ».
    if (m_barre_filtres != nullptr) {
        m_barre_filtres->rafraichir_listes();
        // Les deux seuls criteres qui peuvent changer tout seuls : les listes. On les relit,
        // pour que le tableau ne reste pas filtre sur un compte ou une categorie supprimee.
        const FiltreTransactions relu = m_barre_filtres->filtre();
        m_filtre_courant.compte_id = relu.compte_id;
        m_filtre_courant.categorie_id = relu.categorie_id;
    }

    // LE point de l'etape U6 : le filtre courant est conserve et repasse a chaque
    // rechargement. Un ajout ne fait donc pas disparaitre les filtres (EX-R4).
    m_modele->definir_transactions(m_service->rechercher(m_filtre_courant));

    // Le « sur N » du resume. Sans filtre, le modele porte toute la base : inutile de la
    // relire. Avec un filtre, le modele ne porte QUE les lignes retenues : la page doit
    // donc demander le total, une fois par rechargement (mesure : voir RAPPORT_VALIDATION).
    if (m_filtre_courant.est_vide()) {
        m_total_base = m_modele->rowCount();
    }
    else {
        m_total_base = m_service->rechercher(FiltreTransactions()).size();
    }

    mise_a_jour_resume();
    mise_a_jour_etat_vide();
    if (m_etiquette_echeances != nullptr && m_service_recurrence != nullptr) {
        const int n = m_service_recurrence->compter_dans_les_jours(QDate::currentDate(), 7);
        m_etiquette_echeances->setText(tr("%1 échéance(s) cette semaine").arg(n));
    }

    if (identifiant != 0) {
        for (int ligne = 0; ligne < m_proxy->rowCount(); ++ligne) {
            const QModelIndex source = m_proxy->mapToSource(m_proxy->index(ligne, 0));
            if (m_modele->transaction_a(source.row()).id == identifiant) {
                m_vue->selectRow(ligne);
                break;
            }
        }
    }
    mise_a_jour_boutons();
}

void PageTransactions::appliquer_filtres()
{
    if (m_barre_filtres == nullptr) {
        return;
    }

    // Le TEXTE cherche fait partie du filtre depuis M6-T1/S1 : c'est le service qui
    // l'applique, en C++, sans casse ni accents, et lui seul. Le proxy ne filtre plus
    // rien (le defaut M6-3 — deux recherches qui divergent — est solde ici).
    const FiltreTransactions filtre = m_barre_filtres->filtre();

    // RM-R1 : la coherence du filtre est jugee par le SERVICE, pas recopiee dans la page.
    // Un filtre refuse laisse le tableau tel quel et son message s'affiche sous la barre.
    if (m_service != nullptr) {
        const Resultat validation = m_service->valider_filtre(filtre);
        if (!validation.est_succes()) {
            m_barre_filtres->afficher_erreur(validation.message());
            return;
        }
        m_barre_filtres->afficher_erreur(QString());
    }

    m_modele->mettre_en_evidence_jour(QDate());
    m_vue->setStyleSheet(QString());
    m_filtre_courant = filtre;
    // rafraichir() relit avec m_filtre_courant, remet le resume et les etats vides a jour,
    // et garde la ligne selectionnee : une seule route de rechargement pour toute la page.
    rafraichir();
}

void PageTransactions::mise_a_jour_resume()
{
    // Le resume porte sur ce qui est AFFICHE, pas sur tout ce qui existe : l'utilisateur
    // qui filtre sur « Alimentation » veut le total d'Alimentation.
    qint64 revenus = 0;
    qint64 depenses = 0;
    int visibles = m_proxy->rowCount();

    for (int ligne = 0; ligne < visibles; ++ligne) {
        const QModelIndex source = m_proxy->mapToSource(m_proxy->index(ligne, 0));
        const Transaction transaction = m_modele->transaction_a(source.row());
        if (transaction.type == TypeTransaction::revenu) {
            revenus += transaction.montant;
        }
        else {
            depenses += transaction.montant;
        }
    }

    const qint64 solde = revenus - depenses;
    m_nombre->setText(QString::number(visibles));
    m_revenus->setText(formater_montant(revenus));
    m_depenses->setText(formater_montant(depenses));
    m_solde->setText(formater_montant(solde));
    Theme::appliquer_variante(m_solde, solde < 0 ? QStringLiteral("soldeNegatif")
                                                  : QStringLiteral("soldePositif"));

    if (m_barre_filtres != nullptr) {
        m_barre_filtres->afficher_resume(visibles, m_total_base);
    }
}

void PageTransactions::mise_a_jour_etat_vide()
{
    // Depuis le lot L7, c'est le SERVICE qui retire les lignes : quand un filtre ne trouve
    // rien, le modele est vide et « aucune operation » ne veut plus dire « la base est
    // vide ». C'est le filtre qui tranche, et lui seul.
    const bool filtre_actif = !m_filtre_courant.est_vide();
    const bool rien_affiche = m_modele->rowCount() == 0;
    const bool base_vide = rien_affiche && !filtre_actif;

    m_vue->setVisible(!rien_affiche);
    m_etat_vide->setVisible(base_vide);
    m_etat_filtre->setVisible(rien_affiche && filtre_actif);

    // La barre garde sa place quand un filtre cache tout : c'est par elle qu'on en sort.
    // Elle disparait seulement quand il n'y a vraiment rien a filtrer.
    m_barre_filtres->setVisible(!base_vide);
}

int PageTransactions::ligne_source_selectionnee() const
{
    const QModelIndexList choix = m_vue->selectionModel()->selectedRows();
    if (choix.isEmpty()) {
        return -1;
    }
    // mapToSource : la ligne affichee n'est pas la ligne du modele des que le tableau est
    // trie (piege 2 de la fiche M4).
    return m_proxy->mapToSource(choix.first()).row();
}

void PageTransactions::mise_a_jour_boutons()
{
    const bool actif = ligne_source_selectionnee() >= 0;
    m_bouton_modifier->setEnabled(actif);
    m_bouton_supprimer->setEnabled(actif);
}

void PageTransactions::ajouter()
{
    ouvrir_ajout(nullptr);
}

void PageTransactions::saisie_rapide()
{
    DialogueSaisieRapide boite(this);
    if (boite.exec() != QDialog::Accepted) { return; }
    const QList<Categorie> categories = m_service_categories ? m_service_categories->lister() : QList<Categorie>();
    const SaisieAnalysee saisie = AnalyseurSaisie::analyser(boite.phrase(), categories, QDate::currentDate());
    ouvrir_ajout(&saisie);
}

void PageTransactions::ouvrir_ajout(const SaisieAnalysee *saisie)
{
    // Recette R1 de la fiche M4 : sans compte, il n'y a rien a saisir, et on le dit
    // avant d'ouvrir une fenetre vide.
    if (m_service_comptes != nullptr && m_service_comptes->lister().isEmpty()) {
        Composants::informer(this, tr("Aucun compte"),
                             tr("Créez d'abord un compte : une opération se rattache "
                                "toujours à un compte."));
        return;
    }

    DialogueTransaction dialogue(m_service, m_service_comptes, m_service_categories,
                                 Transaction(), this);
    // Sprint 08 : le champ des etiquettes n'existe que si la page a le service. Sans lui, le
    // dialogue est exactement celui d'avant (c'est ce qui garde test_dialogue_solde intact).
    dialogue.installer_etiquettes(m_service_etiquettes);
    if (saisie) { dialogue.appliquer_saisie_rapide(*saisie); }
    if (dialogue.exec() == QDialog::Accepted) {
        // Le service emet transactions_modifiees : la page s'est deja rechargee. Un
        // rechargement de plus ne coute rien et garantit l'etat si le signal changeait.
        rafraichir();
        const int identifiant = dialogue.id_enregistre();
        for (int ligne = 0; ligne < m_proxy->rowCount(); ++ligne) {
            const QModelIndex source = m_proxy->mapToSource(m_proxy->index(ligne, 0));
            if (m_modele->transaction_a(source.row()).id == identifiant) {
                m_vue->selectRow(ligne);
                break;
            }
        }

        // Sprint 07 : « Annuler » sur un ajout supprime l'operation qui vient d'etre creee.
        // C'est le meme geste que la suppression, avec le meme filet : la ligne est deja en
        // base, l'annulation la retire vraiment.
        confirmer_par_toast(tr("Opération enregistrée"), tr("Annuler"), Toast::DUREE_STANDARD,
                            [this, identifiant]() {
                                if (!m_service->supprimer(identifiant).est_succes()) {
                                    return;
                                }
                                rafraichir();
                                annoncer_toast(tr("Opération annulée"), Toast::Type::info);
                            });
    }
}

void PageTransactions::modifier_selection()
{
    const int ligne = ligne_source_selectionnee();
    if (ligne < 0 || m_service == nullptr) {
        return;
    }

    const Transaction existante = m_modele->transaction_a(ligne);
    if (existante.id == 0) {
        return;
    }

    DialogueTransaction dialogue(m_service, m_service_comptes, m_service_categories, existante,
                                 this);
    dialogue.installer_etiquettes(m_service_etiquettes);
    if (dialogue.exec() == QDialog::Accepted) {
        rafraichir();
        annoncer_toast(tr("Opération modifiée"), Toast::Type::succes);
    }
}

void PageTransactions::installer_notifications(PileToasts *pile)
{
    m_toasts = pile;
}

void PageTransactions::annoncer_toast(const QString &texte, Toast::Type type)
{
    if (m_toasts == nullptr) {
        return;
    }
    m_toasts->notifier(texte, type);
}

void PageTransactions::confirmer_par_toast(const QString &texte, const QString &action,
                                           int duree_en_ms,
                                           const std::function<void()> &annulation, bool est_suppression)
{
    if (m_toasts == nullptr) {
        return;
    }

    Toast *toast = m_toasts->notifier_prioritaire(texte, Toast::Type::succes, action, duree_en_ms);
    if (toast == nullptr) {
        // Capacite saturee par trois actions distinctes : aucune action factice n'est
        // mise en attente. Les parcours actuels en exposent au plus deux sortes.
        return;
    }
    // La deduplication rafraichit le toast : seule la derniere operation correspond
    // au bouton. Ne pas cumuler des connexions pour les operations precedentes.
    disconnect(toast, &Toast::action_demandee, this, nullptr);
    connect(toast, &Toast::action_demandee, this, annulation);
    if (est_suppression) { m_toast_suppression = toast; }
}

void PageTransactions::supprimer_selection()
{
    const int ligne = ligne_source_selectionnee();
    if (ligne < 0 || m_service == nullptr) {
        return;
    }

    const Transaction victime = m_modele->transaction_a(ligne);
    if (victime.id == 0) {
        return;
    }

    const QString montant = (victime.type == TypeTransaction::depense ? QStringLiteral("- ")
                                                                     : QStringLiteral("+ "))
                            + formater_montant(victime.montant);
    const QString description = victime.description.isEmpty() ? tr("(sans description)")
                                                               : victime.description;

    const bool confirme = Composants::confirmer(
        this, tr("Supprimer l'opération"),
        tr("Supprimer cette opération ?\n\n%1 — %2 — %3\n\nLe solde du compte sera "
           "recalculé. Cette action est définitive.")
            .arg(victime.date_operation.toString(QStringLiteral("dd/MM/yyyy")), description,
                 montant),
        tr("Supprimer"), true);
    if (!confirme) {
        return;
    }

    // Sprint 07 (N-6) : la suppression devient annulable. La ligne quitte la base tout de
    // suite (aucune transaction fantome), mais le service en garde une copie six secondes,
    // le temps que le toast propose « Annuler ». Au-dela, il n'y a plus rien a restaurer.
    const Resultat resultat = m_service->supprimer_reversiblement(victime.id);
    if (!resultat.est_succes()) {
        Composants::informer(this, tr("Suppression impossible"), resultat.message());
        return;
    }
    rafraichir();

    proposer_annulation_suppression();
}
void PageTransactions::proposer_annulation_suppression()
{
    // Six secondes, pas quatre : le geste detruit quelque chose, on laisse le temps de se
    // raviser. Le service garde une copie de la ligne pendant ce temps (supprimer_
    // reversiblement) ; au-dela, il n'y a plus rien a restaurer et le toast a disparu.
    confirmer_par_toast(
        tr("Transaction supprimée"), tr("Annuler"), Toast::DUREE_ANNULABLE, [this]() {
            if (!m_service->restaurer().est_succes()) {
                Composants::informer(this, tr("Rétablissement impossible"),
                                     tr("L'opération n'a pas pu être rétablie."));
                return;
            }
            rafraichir();
            annoncer_toast(tr("Suppression annulée"), Toast::Type::info);
        }, true);
}

void PageTransactions::action_principale()
{
    ajouter();
}

void PageTransactions::supprimer_ligne()
{
    supprimer_selection();
}

void PageTransactions::rafraichir_affichage()
{
    rafraichir();
}

void PageTransactions::effacer_filtres()
{
    // Echap : la barre de filtres revient a la liste complete (EX-R3). C'est la meme fonction
    // que le bouton « Reinitialiser » de la barre : le clavier ne fait pas une seconde regle.
    if (m_barre_filtres) {
        m_barre_filtres->reinitialiser();
        appliquer_filtres();
    }
}

// S10 : transfert d'une date exacte depuis le calendrier, sans doubler la recherche.
void PageTransactions::filtrer_sur_jour(const QDate &date)
{
    if (m_barre_filtres && date.isValid()) {
        m_barre_filtres->filtrer_sur_jour(date);
        // Le calendrier transmet un jour, pas l'identité d'une opération. Mettre en
        // évidence toutes les lignes correspondantes sans en sélectionner arbitrairement une.
        m_modele->mettre_en_evidence_jour(date);
        // La feuille de style globale Qt 5.12 prime parfois sur BackgroundRole.
        // La vue ne contient ici que le jour filtré : teinter ses cellules sans
        // sélectionner une transaction ni modifier les actions de suppression.
        m_vue->setStyleSheet(QStringLiteral("QTableView::item { background: %1; } ").arg(Theme::selection()));
        const int generation = property("generationSurbrillanceJour").toInt() + 1;
        setProperty("generationSurbrillanceJour", generation);
        QTimer::singleShot(5000, this, [this,generation]() {
            if (property("generationSurbrillanceJour").toInt() == generation) {
                m_modele->mettre_en_evidence_jour(QDate());
                m_vue->setStyleSheet(QString());
            }
        });
        if (m_proxy->rowCount()>0) m_vue->scrollTo(m_proxy->index(0,0));
    }
}
