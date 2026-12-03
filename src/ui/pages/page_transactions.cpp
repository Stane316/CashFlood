// ----------------------------------------------------------------------------
// page_transactions.cpp
// Role : implementation de page_transactions.h.
// Module : M4 (transactions), etage U, lots U1 et U2   Date : 03/12/2026
// ----------------------------------------------------------------------------
#include "page_transactions.h"

#include <QHBoxLayout>
#include <QResizeEvent>
#include <QStyle>
#include <QTimer>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/formatage_montant.h"
#include "core/services/service_transaction.h"
#include "ui/composants.h"
#include "ui/icones.h"
#include "ui/jetons.h"
#include "ui/retours.h"
#include "ui/theme.h"

namespace
{
// Colonnes de la fiche M4, etape U2, dans l'ordre impose : la date d'abord (c'est par
// elle qu'on cherche), le montant en dernier (c'est par lui qu'on conclut).
enum Colonne
{
    ColonneDate = 0,
    ColonneDescription,
    ColonneCategorie,
    ColonneCompte,
    ColonneType,
    ColonneMontant,
    NombreColonnes
};

// Un libelle court et lisible pour le type : « Revenu » / « Depense ».
QString libelle_type(TypeTransaction type)
{
    return type == TypeTransaction::revenu ? QObject::tr("Revenu") : QObject::tr("Dépense");
}

// La date telle que la lit un habitant du Benin : 20/11/2026, et non 2026-11-20.
QString libelle_date(const QDate &date)
{
    return date.isValid() ? date.toString(QStringLiteral("dd/MM/yyyy")) : QObject::tr("date inconnue");
}
}

PageTransactions::PageTransactions(ServiceTransaction *service,
                                   DepotCompte *comptes,
                                   DepotCategorie *categories,
                                   QWidget *parent)
    : QWidget(parent)
    , m_service(service)
    , m_comptes(comptes)
    , m_categories(categories)
{
    auto *disposition = new QVBoxLayout(this);
    disposition->setContentsMargins(0, 0, 0, 0);
    disposition->setSpacing(Jetons::Espace::l);

    // --- Resume : quatre nombres, en blocs separes ------------------------
    // Mesure du 03/12 : une seule etiquette pour les quatre nombres etait coupee des
    // que la fenetre descendait a 900 px (« Solde 1 »). Un bloc par nombre ne se coupe
    // pas : il se resserre.
    auto *carte_resume = Composants::carte(this);
    auto *disposition_resume = new QHBoxLayout(carte_resume);
    disposition_resume->setContentsMargins(Jetons::Espace::xl, Jetons::Espace::l,
                                           Jetons::Espace::xl, Jetons::Espace::l);
    disposition_resume->setSpacing(Jetons::Espace::xxl);

    disposition_resume->addWidget(creer_bloc_resume(tr("Opérations"), m_nombre, carte_resume));
    disposition_resume->addWidget(creer_bloc_resume(tr("Revenus"), m_revenus, carte_resume));
    disposition_resume->addWidget(creer_bloc_resume(tr("Dépenses"), m_depenses, carte_resume));
    disposition_resume->addWidget(creer_bloc_resume(tr("Solde"), m_solde, carte_resume));
    disposition_resume->addStretch(1);

    disposition->addWidget(carte_resume);

    // --- Le tableau (C8) ---------------------------------------------------
    m_tableau = Composants::tableau(
        QStringList{ tr("Date"), tr("Description"), tr("Catégorie"), tr("Compte"),
                     tr("Type"), tr("Montant") },
        this);
    // Largeurs mesurees a la capture du 03/12 : a 110 px la date s'affichait
    // « 25/11/20… », et une description en largeur fixe etait coupee des que la
    // fenetre se reduisait. Regle retenue : la DATE et le MONTANT ont une largeur
    // fixe (ce sont des formats constants), la DESCRIPTION prend tout le reste,
    // les trois colonnes de libelles s'ajustent a leur contenu.
    m_tableau->setColumnWidth(ColonneDate, 128);
    m_tableau->horizontalHeader()->setSectionResizeMode(ColonneDate, QHeaderView::Fixed);
    m_tableau->horizontalHeader()->setSectionResizeMode(ColonneCategorie, QHeaderView::ResizeToContents);
    m_tableau->horizontalHeader()->setSectionResizeMode(ColonneCompte, QHeaderView::ResizeToContents);
    m_tableau->horizontalHeader()->setSectionResizeMode(ColonneType, QHeaderView::ResizeToContents);
    m_tableau->horizontalHeader()->setSectionResizeMode(ColonneDescription, QHeaderView::Stretch);
    m_tableau->horizontalHeader()->setSectionResizeMode(ColonneMontant, QHeaderView::Fixed);
    m_tableau->setColumnWidth(ColonneMontant, 150);
    m_tableau->horizontalHeader()->setStretchLastSection(false);
    disposition->addWidget(m_tableau, 1);

    // --- Etat vide (C6) ----------------------------------------------------
    m_etat_vide = new EtatVide(
        tr("Aucune opération pour l'instant"),
        tr("Les dépenses et les revenus que vous enregistrerez apparaîtront ici, du plus "
           "récent au plus ancien, avec leur catégorie et leur compte."),
        tr("Ajouter une opération"),
        Icones::Nom::Transactions,
        this);
    // L'action de l'etat vide ouvre la saisie : elle arrive avec le lot U3. En attendant,
    // le bouton est present mais inactif, et il le dit.
    if (auto *bouton = m_etat_vide->findChild<QPushButton *>()) {
        bouton->setEnabled(false);
        bouton->setToolTip(tr("La saisie des opérations arrive avec le lot M4-U3."));
    }
    disposition->addWidget(m_etat_vide, 1);

    // Le service previent quand quelque chose change : la page se redessine d'elle-meme.
    if (m_service != nullptr) {
        connect(m_service, &ServiceTransaction::transactions_modifiees,
                this, &PageTransactions::rafraichir);
    }

    rafraichir();
}

PageTransactions::~PageTransactions() = default;

// Une legende courte au-dessus, la valeur en dessous : le bloc se resserre sans se couper.
QWidget *PageTransactions::creer_bloc_resume(const QString &legende, QLabel *&valeur, QWidget *parent)
{
    auto *bloc = new QWidget(parent);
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

void PageTransactions::resizeEvent(QResizeEvent *evenement)
{
    QWidget::resizeEvent(evenement);
    // Piege mesure : au moment ou la page est redimensionnee, le tableau n'a pas encore
    // sa nouvelle largeur (la mise en page des enfants vient apres). On repousse donc la
    // mesure d'un tour de boucle, sinon la colonne restait masquee en grand ecran.
    QTimer::singleShot(0, this, &PageTransactions::ajuster_colonnes);
}

void PageTransactions::rafraichir()
{
    if (m_service == nullptr) {
        remplir_tableau(QList<Transaction>());
        return;
    }

    // Filtre vide = tout, dans l'ordre du service : date decroissante puis identifiant
    // decroissant. La page ne retrie jamais : deux ordres differents selon l'ecran
    // donneraient deux verites.
    const QList<Transaction> transactions = m_service->rechercher(FiltreTransactions());

    remplir_tableau(transactions);
    mise_a_jour_resume(transactions);
    mise_a_jour_etat_vide(transactions.size());
    ajuster_colonnes();
}

void PageTransactions::remplir_tableau(const QList<Transaction> &transactions)
{
    m_tableau->setRowCount(transactions.size());

    for (int ligne = 0; ligne < transactions.size(); ++ligne) {
        const Transaction &transaction = transactions.at(ligne);

        m_tableau->setItem(ligne, ColonneDate,
                           Composants::cellule(libelle_date(transaction.date_operation)));
        m_tableau->setItem(ligne, ColonneDescription,
                           Composants::cellule(transaction.description.isEmpty()
                                                   ? tr("(sans description)")
                                                   : transaction.description));
        m_tableau->setItem(ligne, ColonneCategorie,
                           Composants::cellule(nom_categorie(transaction.categorie_id)));
        m_tableau->setItem(ligne, ColonneCompte,
                           Composants::cellule(nom_compte(transaction.compte_id)));
        m_tableau->setItem(ligne, ColonneType, Composants::cellule(libelle_type(transaction.type)));

        // Le montant est TOUJOURS positif en base (RM-T1) : c'est le type qui donne le
        // signe. On ecrit donc le signe a l'affichage, jamais dans la donnee.
        const bool depense = transaction.type == TypeTransaction::depense;
        const QString montant = (depense ? QStringLiteral("- ") : QStringLiteral("+ "))
                                + formater_montant(transaction.montant);
        auto *case_montant = Composants::cellule_montant(montant, depense);
        case_montant->setData(Qt::UserRole, transaction.id);
        m_tableau->setItem(ligne, ColonneMontant, case_montant);
    }
}

void PageTransactions::mise_a_jour_resume(const QList<Transaction> &transactions)
{
    qint64 revenus = 0;
    qint64 depenses = 0;
    for (const Transaction &transaction : transactions) {
        if (transaction.type == TypeTransaction::revenu)
            revenus += transaction.montant;
        else
            depenses += transaction.montant;
    }
    const qint64 solde = revenus - depenses;

    m_nombre->setText(QString::number(transactions.size()));
    m_revenus->setText(formater_montant(revenus));
    m_depenses->setText(formater_montant(depenses));
    m_solde->setText(formater_montant(solde));
    // Le solde est le seul nombre qui peut etre negatif : il porte sa couleur, et il ne
    // porte QUE sa couleur (une variante du theme, jamais une valeur ecrite ici).
    Theme::appliquer_variante(m_solde, solde < 0 ? QStringLiteral("soldeNegatif")
                                                  : QStringLiteral("soldePositif"));
}

void PageTransactions::mise_a_jour_etat_vide(int nombre)
{
    const bool vide = nombre == 0;
    m_tableau->setVisible(!vide);
    if (m_etat_vide != nullptr)
        m_etat_vide->setVisible(vide);
}

void PageTransactions::ajuster_colonnes()
{
    if (m_tableau == nullptr)
        return;

    QHeaderView *entetes = m_tableau->horizontalHeader();

    // 1. On repart d'un tableau complet : les colonnes masquees au tour precedent sont
    //    remises AVANT toute mesure (une colonne masquee ne se mesure pas, et lui donner
    //    une largeur ensuite la laissait compter dans l'entete : 633 px mesures pour
    //    568 px de colonnes, d'ou une barre horizontale).
    m_tableau->setColumnHidden(ColonneType, false);
    m_tableau->setColumnHidden(ColonneCategorie, false);

    const QHeaderView::ResizeMode fixe = QHeaderView::Fixed;
    for (int colonne = 0; colonne < NombreColonnes; ++colonne)
        entetes->setSectionResizeMode(colonne, fixe);

    // 2. Qt mesure mieux que la main : resizeColumnToContents passe par le delegate, donc
    //    par la feuille de style (police ET remplissage des cases). Mesurer avec
    //    QFontMetrics ignorait la police du theme : tout sortait tronque (« 25/11/20… »,
    //    « + 3 600 FC… »). Mesure du 03/12.
    const int colonnes_de_contenu[] = { ColonneDate, ColonneCategorie, ColonneCompte,
                                        ColonneType, ColonneMontant };
    for (const int colonne : colonnes_de_contenu) {
        m_tableau->resizeColumnToContents(colonne);
        m_tableau->setColumnWidth(colonne, m_tableau->columnWidth(colonne) + 2);
    }
    // Une date complete doit toujours tenir, quelle que soit la donnee la plus large.
    m_tableau->setColumnWidth(ColonneDate, qMax(m_tableau->columnWidth(ColonneDate), 120));

    // 3. Le reste va a la description. La barre de defilement verticale occupe sa place
    //    des qu'il y a des lignes : on la retranche d'office, sinon elle apparait apres
    //    le calcul et pousse la colonne des montants hors de l'ecran.
    const int disponible = m_tableau->width() - 2
                           - m_tableau->style()->pixelMetric(QStyle::PM_ScrollBarExtent);
    const int minimum_description = 110;
    const int largeur_categorie = m_tableau->columnWidth(ColonneCategorie);
    const int largeur_type = m_tableau->columnWidth(ColonneType);

    int occupe = m_tableau->columnWidth(ColonneDate) + largeur_categorie
                 + m_tableau->columnWidth(ColonneCompte) + m_tableau->columnWidth(ColonneMontant)
                 + largeur_type;
    int reste = disponible - occupe;

    // 4. Degradation dans l'ordre du moins utile au plus utile. La fenetre peut descendre
    //    a 880 px : a cette largeur, six colonnes ne tiennent pas et la description
    //    n'aurait plus que quelques pixels.
    //      - d'abord « Type » : le signe et la couleur du montant le disent deja ;
    //      - ensuite « Catégorie » : le compte et le montant disent l'essentiel.
    bool masquer_type = false;
    bool masquer_categorie = false;
    if (reste < minimum_description) {
        masquer_type = true;
        occupe -= largeur_type;
        reste = disponible - occupe;
    }
    if (reste < minimum_description) {
        masquer_categorie = true;
        occupe -= largeur_categorie;
        reste = disponible - occupe;
    }

    // 5. On applique : d'abord les largeurs, le masquage en dernier.
    m_tableau->setColumnWidth(ColonneDescription, qMax(minimum_description, reste));
    m_tableau->setColumnHidden(ColonneType, masquer_type);
    m_tableau->setColumnHidden(ColonneCategorie, masquer_categorie);
}

QString PageTransactions::nom_compte(int identifiant) const
{
    if (m_comptes != nullptr) {
        const Compte compte = m_comptes->trouver(identifiant);
        if (compte.id != 0)
            return compte.nom;
    }
    return tr("compte inconnu (%1)").arg(identifiant);
}

QString PageTransactions::nom_categorie(int identifiant) const
{
    if (m_categories != nullptr) {
        const Categorie categorie = m_categories->trouver(identifiant);
        if (categorie.id != 0)
            return categorie.nom;
    }
    return tr("catégorie inconnue (%1)").arg(identifiant);
}
