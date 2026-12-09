// ----------------------------------------------------------------------------
// dialogue_transaction.cpp
// Role : implementation de dialogue_transaction.h.
// Module : M4 (transactions), fiche M4 etape U3   Auteur : Stane   Date : 03/12/2026
// ----------------------------------------------------------------------------
#include "dialogue_transaction.h"
#include "ui_dialogue_transaction.h"

#include <QComboBox>
#include <QIcon>
#include <QDateEdit>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>

#include "core/formatage_montant.h"
#include "core/modele/compte.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "core/services/service_transaction.h"
#include "ui/composants.h"
#include "ui/jetons.h"
#include "ui/delegues/delegue_pastille.h"
#include "ui/theme.h"

namespace
{
// Ligne du champ « Compte » dans le QFormLayout de la maquette (0 = type d'operation).
// Nommee ici parce qu'elle sert a deux endroits : le message d'erreur du champ et le
// solde du compte (C13).
const int LIGNE_COMPTE = 3;
}   // namespace

DialogueTransaction::DialogueTransaction(ServiceTransaction *service,
                                         ServiceCompte *comptes,
                                         ServiceCategorie *categories,
                                         const Transaction &existant,
                                         QWidget *parent)
    : QDialog(parent)
    , m_ui(new Ui::DialogueTransaction)
    , m_service(service)
    , m_comptes(comptes)
    , m_categories(categories)
    , m_existant(existant)
{
    m_ui->setupUi(this);
    // La maquette reserve une hauteur ; on laisse la disposition calculer la taille
    // exacte, sinon une bande vide apparait sous les boutons (constat du lot U-1).
    m_ui->disposition_principale->setSizeConstraint(QLayout::SetFixedSize);

    const bool creation = m_existant.id == 0;
    setWindowTitle(creation ? tr("Nouvelle transaction") : tr("Modifier la transaction"));
    m_ui->bouton_valider->setText(creation ? tr("Ajouter") : tr("Enregistrer"));
    Composants::habiller_bouton(m_ui->bouton_valider, Composants::Variante::Principal);
    Composants::habiller_bouton(m_ui->bouton_annuler, Composants::Variante::Secondaire);
    Theme::appliquer_variante(m_ui->etiquette_erreur, QStringLiteral("etiquetteErreur"));
    m_ui->etiquette_erreur->clear();
    // L'etiquette globale de la maquette reste en place mais ne sert plus : chaque
    // message va SOUS son champ (C3 du socle visuel).
    m_ui->etiquette_erreur->setVisible(false);

    preparer_messages_erreur();
    remplir_listes();
    installer_solde_du_compte();
    rafraichir_solde_du_compte();

    if (creation) {
        m_ui->selecteur_date_operation->setDate(QDate::currentDate());
    } else {
        m_ui->case_revenu->setChecked(m_existant.type == TypeTransaction::revenu);
        m_ui->case_depense->setChecked(m_existant.type == TypeTransaction::depense);
        // Le montant est relu avec la meme fonction que partout (RT-02).
        m_ui->champ_montant->setText(formater_montant(m_existant.montant));
        if (m_existant.date_operation.isValid()) {
            m_ui->selecteur_date_operation->setDate(m_existant.date_operation);
        }
        const int rang_compte = m_ui->liste_deroulante_compte->findData(m_existant.compte_id);
        if (rang_compte >= 0) {
            m_ui->liste_deroulante_compte->setCurrentIndex(rang_compte);
        }
        const int rang_categorie =
            m_ui->liste_deroulante_categorie->findData(m_existant.categorie_id);
        if (rang_categorie >= 0) {
            m_ui->liste_deroulante_categorie->setCurrentIndex(rang_categorie);
        }
        m_ui->champ_description->setText(m_existant.description);
    }

    connect(m_ui->bouton_annuler, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_ui->bouton_valider, &QPushButton::clicked, this, &DialogueTransaction::accept);
    m_ui->bouton_valider->setDefault(true);

    m_ui->champ_montant->setFocus();
    m_ui->champ_montant->selectAll();
}

DialogueTransaction::~DialogueTransaction()
{
    delete m_ui;
}

int DialogueTransaction::id_enregistre() const
{
    return m_id_enregistre;
}

void DialogueTransaction::preparer_messages_erreur()
{
    // Un message par champ, place SOUS le champ concerne : il occupe exactement la place
    // necessaire et disparait sans laisser de trou (methode du dialogue des comptes).
    struct Paquet
    {
        QWidget *champ;
        QLabel **cible;
        int ligne;
    };

    m_erreur_montant = new QLabel(this);
    m_erreur_date = new QLabel(this);
    m_erreur_compte = new QLabel(this);
    m_erreur_categorie = new QLabel(this);
    m_erreur_description = new QLabel(this);

    const Paquet paquets[] = {
        { m_ui->champ_montant, &m_erreur_montant, 1 },
        { m_ui->selecteur_date_operation, &m_erreur_date, 2 },
        { m_ui->liste_deroulante_compte, &m_erreur_compte, 3 },
        { m_ui->liste_deroulante_categorie, &m_erreur_categorie, 4 },
        { m_ui->champ_description, &m_erreur_description, 5 },
    };

    for (const Paquet &paquet : paquets) {
        QLabel *etiquette = *paquet.cible;
        etiquette->setObjectName(QStringLiteral("erreurChamp"));
        etiquette->setWordWrap(true);
        etiquette->setVisible(false);

        auto *conteneur = new QWidget(this);
        auto *disposition = new QVBoxLayout(conteneur);
        disposition->setContentsMargins(0, 0, 0, 0);
        disposition->setSpacing(0);
        m_ui->disposition_champs->removeWidget(paquet.champ);
        disposition->addWidget(paquet.champ);
        disposition->addWidget(etiquette);
        m_ui->disposition_champs->setWidget(paquet.ligne, QFormLayout::FieldRole, conteneur);
    }
}

void DialogueTransaction::remplir_listes()
{
    // addItem(nom, id) puis currentData() : on ne lit JAMAIS le texte affiche, sinon deux
    // categories du meme nom ou un renommage casseraient l'enregistrement (piege 8 de la
    // fiche M4).
    if (m_comptes != nullptr) {
        const QList<Compte> comptes = m_comptes->lister();
        for (const Compte &compte : comptes) {
            m_ui->liste_deroulante_compte->addItem(compte.nom, compte.id);
        }
    }

    if (m_categories != nullptr) {
        const QList<Categorie> categories = m_categories->lister();
        for (const Categorie &categorie : categories) {
            // BO-3 (CO-9) : la meme pastille que dans le tableau des operations.
            m_ui->liste_deroulante_categorie->addItem(
                QIcon(Composants::pastille_categorie(categorie.couleur,
                                                     DeleguePastille::COTE_PASTILLE)),
                categorie.nom, categorie.id);
        }

        // « Divers » par defaut (maquette 2) : c'est la categorie de repli du produit.
        const Categorie divers = m_categories->divers();
        m_ui->liste_deroulante_categorie->setItemDelegate(
            new DeleguePastille(m_ui->liste_deroulante_categorie));
        m_ui->liste_deroulante_categorie->setIconSize(
            QSize(DeleguePastille::COTE_PASTILLE, DeleguePastille::COTE_PASTILLE));
        const int rang = m_ui->liste_deroulante_categorie->findData(divers.id);
        if (rang >= 0) {
            m_ui->liste_deroulante_categorie->setCurrentIndex(rang);
        }
    }

    // Sans compte, il n'y a rien a saisir : le bouton ne peut pas valider. La page
    // previent avant d'ouvrir (recette R1 de la fiche M4) ; ceci est le dernier filet.
    const bool possible =
        m_ui->liste_deroulante_compte->count() > 0 && m_ui->liste_deroulante_categorie->count() > 0;
    m_ui->bouton_valider->setEnabled(possible);
    if (!possible) {
        m_ui->bouton_valider->setToolTip(tr("Créez d'abord un compte et vérifiez les catégories."));
    }
}

void DialogueTransaction::effacer_erreurs()
{
    const QLabel *etiquettes[] = { m_erreur_montant, m_erreur_date, m_erreur_compte,
                                   m_erreur_categorie, m_erreur_description };
    for (const QLabel *etiquette : etiquettes) {
        if (etiquette != nullptr) {
            auto *modifiable = const_cast<QLabel *>(etiquette);
            modifiable->clear();
            modifiable->setVisible(false);
        }
    }
}

void DialogueTransaction::montrer_erreur(QLabel *etiquette, const QString &message)
{
    if (etiquette == nullptr) {
        return;
    }

    etiquette->setText(message);
    etiquette->setVisible(true);
}

QLabel *DialogueTransaction::etiquette_pour_message(const QString &message) const
{
    // Les messages sont ceux du service, mot pour mot (fiche M4, section 2.3). On les
    // reclasse ici par sujet, sans les modifier : c'est le seul role de cette fonction.
    const QString texte = message.toLower();
    if (texte.contains(QStringLiteral("montant"))) {
        return m_erreur_montant;
    }
    if (texte.contains(QStringLiteral("date"))) {
        return m_erreur_date;
    }
    if (texte.contains(QStringLiteral("compte"))) {
        return m_erreur_compte;
    }
    if (texte.contains(QStringLiteral("catégorie")) ||
        texte.contains(QStringLiteral("categorie"))) {
        return m_erreur_categorie;
    }
    if (texte.contains(QStringLiteral("description"))) {
        return m_erreur_description;
    }
    return nullptr;
}

void DialogueTransaction::accept()
{
    effacer_erreurs();

    // 1. Lecture du montant : c'est une lecture, pas une regle metier. Un texte qui n'est
    //    pas un entier n'arrive jamais au service (fiche M4, maquette 2).
    bool lisible = false;
    const qint64 montant = lire_montant(m_ui->champ_montant->text(), &lisible);
    if (!lisible) {
        montrer_erreur(m_erreur_montant, tr("Le montant doit être un nombre entier."));
        m_ui->champ_montant->setFocus();
        m_ui->champ_montant->selectAll();
        return;
    }

    // 2. Construction de l'operation. Le montant reste POSITIF : c'est le type qui donne
    //    le sens (decision D-05, RM-T1).
    Transaction transaction;
    transaction.id = m_existant.id;
    transaction.type = m_ui->case_revenu->isChecked() ? TypeTransaction::revenu
                                                        : TypeTransaction::depense;
    transaction.montant = montant;
    transaction.date_operation = m_ui->selecteur_date_operation->date();
    transaction.compte_id = m_ui->liste_deroulante_compte->currentData().toInt();
    transaction.categorie_id = m_ui->liste_deroulante_categorie->currentData().toInt();
    transaction.description = m_ui->champ_description->text();

    // 3. Le service decide. L'interface ne reecrit aucune regle : elle affiche.
    const Resultat resultat = (m_existant.id == 0) ? m_service->ajouter(transaction)
                                                   : m_service->modifier(transaction);

    if (!resultat.est_succes()) {
        QLabel *etiquette = etiquette_pour_message(resultat.message());
        if (etiquette != nullptr) {
            montrer_erreur(etiquette, resultat.message());
        } else {
            // Message inattendu : on l'affiche quand meme, en bas, plutot que de le perdre.
            m_ui->etiquette_erreur->setText(resultat.message());
            m_ui->etiquette_erreur->setVisible(true);
        }
        return; // la fenetre reste ouverte : c'est l'exigence de la fiche (U3)
    }

    m_id_enregistre = m_existant.id == 0 ? int(resultat.id_cree()) : m_existant.id;
    QDialog::accept();
}

// ---------------------------------------------------------------------------
// C13 : le solde du compte, au moment ou l'on decide de depenser.
// ---------------------------------------------------------------------------
void DialogueTransaction::installer_solde_du_compte()
{
    // Le .ui n'est PAS modifie : les deux etiquettes sont posees dans le conteneur du
    // champ « Compte », le meme que celui qui porte deja le message d'erreur du champ
    // (voir preparer_messages_erreur). L'ordre voulu est : le champ, le solde,
    // l'avertissement, puis l'erreur.
    auto *ligne = m_ui->disposition_champs->itemAt(LIGNE_COMPTE, QFormLayout::FieldRole);
    auto *conteneur = (ligne != nullptr) ? ligne->widget() : nullptr;
    auto *disposition = (conteneur != nullptr)
                            ? qobject_cast<QVBoxLayout *>(conteneur->layout())
                            : nullptr;
    if (disposition == nullptr) {
        return;   // maquette inattendue : on ne casse rien, on n'affiche rien
    }

    m_solde_compte = new QLabel(this);
    m_solde_compte->setObjectName(QStringLiteral("etiquette_solde_compte"));
    m_solde_compte->setVisible(false);

    m_alerte_solde = new QLabel(this);
    m_alerte_solde->setObjectName(QStringLiteral("alerte_solde_compte"));
    m_alerte_solde->setWordWrap(true);
    m_alerte_solde->setVisible(false);
    // La meme variante que la page Comptes pour un solde negatif : rouge semantique, pose
    // par la feuille globale. Aucune couleur ecrite ici (regle D-0).
    Theme::appliquer_variante(m_alerte_solde, QStringLiteral("soldeNegatif"));

    disposition->insertWidget(1, m_solde_compte);
    disposition->insertWidget(2, m_alerte_solde);

    connect(m_ui->liste_deroulante_compte, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { rafraichir_solde_du_compte(); });
    connect(m_ui->champ_montant, &QLineEdit::textChanged,
            this, [this](const QString &) { rafraichir_solde_du_compte(); });
    connect(m_ui->case_depense, &QRadioButton::toggled,
            this, [this](bool) { rafraichir_solde_du_compte(); });
}

qint64 DialogueTransaction::solde_du_compte(int compte_id, bool *trouve) const
{
    if (trouve != nullptr) {
        *trouve = false;
    }
    if (m_comptes == nullptr) {
        return 0;
    }

    for (const Compte &compte : m_comptes->lister()) {
        if (compte.id != compte_id) {
            continue;
        }
        qint64 solde = m_comptes->solde(compte);
        // En modification, le solde rendu par le service comprend deja l'operation
        // ouverte : on la retire, pour que le chiffre parle de l'etat AVANT cette saisie.
        if (m_existant.id != 0 && m_existant.compte_id == compte_id) {
            const bool est_revenu = (m_existant.type == TypeTransaction::revenu);
            solde -= est_revenu ? m_existant.montant : -m_existant.montant;
        }
        if (trouve != nullptr) {
            *trouve = true;
        }
        return solde;
    }
    return 0;
}

void DialogueTransaction::rafraichir_solde_du_compte()
{
    if (m_solde_compte == nullptr || m_alerte_solde == nullptr) {
        return;
    }

    bool est_trouve = false;
    const int compte_id = m_ui->liste_deroulante_compte->currentData().toInt();
    const qint64 solde = solde_du_compte(compte_id, &est_trouve);
    if (!est_trouve) {
        m_solde_compte->setVisible(false);
        m_alerte_solde->setVisible(false);
        return;
    }

    // Le chiffre est toujours ecrit en clair : la couleur ne porte jamais l'information.
    m_solde_compte->setText(tr("Solde du compte : %1").arg(formater_montant(solde)));
    m_solde_compte->setVisible(true);

    bool est_lisible = false;
    const qint64 montant = lire_montant(m_ui->champ_montant->text(), &est_lisible);
    const bool est_depasse = est_lisible && montant > 0 && m_ui->case_depense->isChecked()
                             && (solde - montant) < 0;
    if (est_depasse) {
        m_alerte_solde->setText(
            tr("Cette dépense met le compte à %1. Le solde devient négatif : "
               "l'enregistrement reste possible.")
                .arg(formater_montant(solde - montant)));
    }
    m_alerte_solde->setVisible(est_depasse);
}
