// ----------------------------------------------------------------------------
// page_comptes.cpp
// Role : implementation de page_comptes.h.
// Module : M2 (comptes), etape U3   Date : 02/12/2026
// ----------------------------------------------------------------------------
#include "page_comptes.h"
#include "ui_page_comptes.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>

#include "core/donnees/depot_transaction.h"
#include "core/formatage_montant.h"
#include "core/services/service_compte.h"
#include "ui/dialogues/dialogue_compte.h"
#include "ui/dialogues/dialogue_suppression_compte.h"
#include "ui/theme.h"

namespace
{
// Solde courant d'un compte : solde initial + revenus - depenses. Le calcul ne fait que
// sommer ce que le depot sait deja compter ; aucune regle metier nouvelle.
qint64 solde_courant(const DepotTransaction *transactions, const Compte &compte)
{
    return compte.solde_initial
           + transactions->somme(compte.id, TypeTransaction::revenu)
           - transactions->somme(compte.id, TypeTransaction::depense);
}
}

PageComptes::PageComptes(ServiceCompte *service, DepotTransaction *transactions, QWidget *parent)
    : QWidget(parent)
    , m_ui(new Ui::PageComptes)
    , m_service(service)
    , m_transactions(transactions)
{
    m_ui->setupUi(this);

    connect(m_ui->bouton_ajouter, &QPushButton::clicked, this, &PageComptes::ajouter);
    connect(m_ui->bouton_modifier, &QPushButton::clicked, this, &PageComptes::modifier);
    connect(m_ui->bouton_supprimer, &QPushButton::clicked, this, &PageComptes::supprimer);
    connect(m_ui->bouton_monter, &QPushButton::clicked, this, &PageComptes::monter);
    connect(m_ui->bouton_descendre, &QPushButton::clicked, this, &PageComptes::descendre);
    connect(m_ui->liste_comptes, &QListWidget::itemSelectionChanged,
            this, &PageComptes::mettre_a_jour_boutons);
    connect(m_ui->liste_comptes, &QListWidget::itemDoubleClicked, this, &PageComptes::modifier);
    // Le service previent quand quelque chose a change : la page se redessine d'elle-meme.
    connect(m_service, &ServiceCompte::comptes_modifies, this, &PageComptes::rafraichir);

    // Chaque compte est presente comme une carte ; le fond de la liste reste celui de la page.
    m_ui->liste_comptes->setFrameShape(QFrame::NoFrame);
    Theme::appliquer_variante(m_ui->liste_comptes, QStringLiteral("listeCartes"));

    // Le titre de la page est deja affiche par la fenetre : on masque celui de la maquette
    // plutot que de le dupliquer a l'ecran.
    m_ui->etiquette_titre->setVisible(false);

    Theme::appliquer_variante(m_ui->bouton_ajouter, QStringLiteral("boutonPrincipal"));
    Theme::appliquer_variante(m_ui->etiquette_solde_total, QStringLiteral("soldeTotal"));

    rafraichir();
}

PageComptes::~PageComptes()
{
    delete m_ui;
}

void PageComptes::rafraichir()
{
    const int id_selectionne = compte_selectionne().id;

    m_ui->liste_comptes->clear();
    const QList<Compte> comptes = m_service->lister();

    qint64 total = 0;
    for (const Compte &compte : comptes)
    {
        const qint64 solde = solde_courant(m_transactions, compte);
        total += solde;

        // Une ligne = un widget : le nom a gauche, le solde a droite, aligne comme dans un
        // releve bancaire. C'est plus lisible qu'une concatenation dans une seule chaine.
        // Hauteur fixee explicitement : laisser QListWidget calculer la hauteur d'une ligne
        // a partir du sizeHint du widget donne des lignes ecrasees (mesure : 12 px de haut,
        // libelles a 0 px). Une hauteur ecrite en clair est previsible sur tous les styles.
        const int hauteur_ligne = 56;

        auto *ligne = new QWidget;
        ligne->setMinimumHeight(hauteur_ligne);
        auto *disposition = new QHBoxLayout(ligne);
        disposition->setContentsMargins(18, 0, 18, 0);
        disposition->setSpacing(12);

        auto *nom = new QLabel(compte.nom);
        nom->setObjectName(QStringLiteral("nomCompte"));

        auto *montant = new QLabel(formater_montant(solde));
        montant->setObjectName(QStringLiteral("soldeCompte"));
        Theme::appliquer_variante(montant, solde < 0 ? QStringLiteral("soldeNegatif")
                                                    : QStringLiteral("soldePositif"));

        disposition->addWidget(nom);
        disposition->addStretch();
        disposition->addWidget(montant);

        auto *element = new QListWidgetItem(m_ui->liste_comptes);
        element->setData(Qt::UserRole, compte.id);
        element->setSizeHint(QSize(0, hauteur_ligne));
        m_ui->liste_comptes->setItemWidget(element, ligne);

        if (compte.id == id_selectionne)
            element->setSelected(true);
    }

    // Etat vide : on garde la liste a l'ecran (masquer la liste elargirait la colonne des
    // boutons et casserait la mise en page) et on y place une carte d'invitation. Le libelle
    // prevu par la maquette pour cela reste donc cache : il faisait doublon avec cette carte.
    m_ui->etiquette_liste_vide->setVisible(false);
    if (comptes.isEmpty())
    {
        auto *invitation = new QLabel(
            QStringLiteral("Aucun compte pour l'instant.\n"
                           "Utilisez « + Ajouter » pour créer votre premier compte."));
        invitation->setObjectName(QStringLiteral("etiquetteListeVide"));
        invitation->setAlignment(Qt::AlignCenter);
        invitation->setWordWrap(true);

        auto *element = new QListWidgetItem(m_ui->liste_comptes);
        element->setFlags(Qt::NoItemFlags);  // carte d'information : ni selectionnable ni cliquable
        element->setSizeHint(QSize(0, 132));
        m_ui->liste_comptes->setItemWidget(element, invitation);
    }

    m_ui->etiquette_solde_total->setText(
        QStringLiteral("Solde total : %1").arg(formater_montant(total)));

    mettre_a_jour_boutons();
}

Compte PageComptes::compte_selectionne() const
{
    const QList<QListWidgetItem *> selection = m_ui->liste_comptes->selectedItems();
    if (selection.isEmpty())
        return Compte();

    const int id = selection.first()->data(Qt::UserRole).toInt();
    for (const Compte &compte : m_service->lister()) {
        if (compte.id == id)
            return compte;
    }
    return Compte();
}

void PageComptes::mettre_a_jour_boutons()
{
    const bool selection = compte_selectionne().id != 0;

    m_ui->bouton_modifier->setEnabled(selection);
    m_ui->bouton_supprimer->setEnabled(selection);
    m_ui->bouton_monter->setEnabled(selection);
    m_ui->bouton_descendre->setEnabled(selection);
}

void PageComptes::ajouter()
{
    DialogueCompte dialogue(m_service, Compte(), this);
    if (dialogue.exec() == QDialog::Accepted)
        rafraichir();
}

void PageComptes::modifier()
{
    const Compte compte = compte_selectionne();
    if (compte.id == 0)
        return;

    DialogueCompte dialogue(m_service, compte, this);
    if (dialogue.exec() == QDialog::Accepted)
        rafraichir();
}

void PageComptes::supprimer()
{
    const Compte compte = compte_selectionne();
    if (compte.id == 0)
        return;

    DialogueSuppressionCompte dialogue(m_service, m_transactions, compte, this);
    if (dialogue.exec() == QDialog::Accepted)
        rafraichir();
}

void PageComptes::monter()
{
    const Compte compte = compte_selectionne();
    if (compte.id != 0)
        m_service->deplacer(compte.id, haut);
}

void PageComptes::descendre()
{
    const Compte compte = compte_selectionne();
    if (compte.id != 0)
        m_service->deplacer(compte.id, bas);
}
