// ----------------------------------------------------------------------------
// dialogue_compte.cpp
// Role : implementation de dialogue_compte.h.
// Module : M2 (comptes), etape U3   Auteur : Stane   Date : 02/12/2026
// ----------------------------------------------------------------------------
#include "dialogue_compte.h"
#include "ui_dialogue_compte.h"

#include <QFormLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>

#include "core/formatage_montant.h"
#include "ui/champs/champ_montant.h"
#include "core/services/service_compte.h"
#include "ui/composants.h"
#include "ui/theme.h"

DialogueCompte::DialogueCompte(ServiceCompte *service, const Compte &existant, QWidget *parent)
    : QDialog(parent)
    , m_ui(new Ui::DialogueCompte)
    , m_service(service)
    , m_existant(existant)
{
    m_ui->setupUi(this);
    // La maquette reserve une hauteur fixe ; on laisse la disposition calculer la taille
    // exacte du dialogue, sinon une bande vide apparait sous les boutons.
    m_ui->disposition_principale->setSizeConstraint(QLayout::SetFixedSize);

    const bool creation = m_existant.id == 0;
    setWindowTitle(creation ? tr("Nouveau compte") : tr("Modifier le compte"));
    m_ui->bouton_valider->setText(creation ? tr("Créer") : tr("Enregistrer"));
    Composants::habiller_bouton(m_ui->bouton_valider, Composants::Variante::Principal);
    Composants::habiller_bouton(m_ui->bouton_annuler, Composants::Variante::Secondaire);
    Theme::appliquer_variante(m_ui->etiquette_erreur, QStringLiteral("etiquetteErreur"));
    m_ui->etiquette_erreur->clear();

    // C3 : deux messages d'erreur, places SOUS leur champ. L'etiquette globale de la
    // maquette reste en place mais ne sert plus (on ne dit plus « erreur » sans dire ou).
    m_ui->etiquette_erreur->setVisible(false);
    m_erreur_nom = new QLabel(this);
    m_erreur_nom->setObjectName(QStringLiteral("erreurChamp"));
    m_erreur_nom->setWordWrap(true);
    m_erreur_nom->setVisible(false);
    m_erreur_solde = new QLabel(this);
    m_erreur_solde->setObjectName(QStringLiteral("erreurChamp"));
    m_erreur_solde->setWordWrap(true);
    m_erreur_solde->setVisible(false);
    // Chaque champ est enveloppe avec SON message : le message occupe exactement la
    // place necessaire, sous la valeur, et disparait sans laisser de trou. Une ligne
    // de formulaire vide laissait un blanc de 30 px (constate a la capture du 03/12).
    auto *conteneur_nom = new QWidget(this);
    auto *disposition_nom = new QVBoxLayout(conteneur_nom);
    disposition_nom->setContentsMargins(0, 0, 0, 0);
    disposition_nom->setSpacing(0);
    m_ui->disposition_champs->removeWidget(m_ui->champ_nom);
    disposition_nom->addWidget(m_ui->champ_nom);
    disposition_nom->addWidget(m_erreur_nom);
    m_ui->disposition_champs->setWidget(0, QFormLayout::FieldRole, conteneur_nom);

    auto *conteneur_solde = new QWidget(this);
    auto *disposition_solde = new QVBoxLayout(conteneur_solde);
    disposition_solde->setContentsMargins(0, 0, 0, 0);
    disposition_solde->setSpacing(0);
    m_ui->disposition_champs->removeWidget(m_ui->champ_solde_initial);
    disposition_solde->addWidget(m_ui->champ_solde_initial);
    disposition_solde->addWidget(m_erreur_solde);
    m_ui->disposition_champs->setWidget(1, QFormLayout::FieldRole, conteneur_solde);

    // C14 (13/12/2026) : plus de zero PRE-REMPLI. Il fallait le supprimer avant de taper
    // le premier chiffre ; c'est desormais un texte fantome, qui s'efface a la premiere
    // frappe. Sur un compte neuf, le champ est donc VIDE, et vide vaut 0 : creer un compte
    // sans argent reste possible sans rien effacer.
    // Le .ui pose un « 0 » en dur dans ce champ : c'est exactement ce qu'il fallait
    // effacer a la main. On le retire ici, une fois pour toutes.
    if (creation) {
        m_ui->champ_solde_initial->clear();
    }
    // qualite:ignore TR-01 un zero d'exemple n'est pas un texte a traduire.
    m_ui->champ_solde_initial->setPlaceholderText(QStringLiteral("0"));
    m_ui->champ_solde_initial->setToolTip(
        tr("Solde du compte à sa création. Laisser vide pour un compte à 0."));

    // Un solde initial PEUT etre negatif (RM-C2) : ce champ-la accepte le signe moins,
    // les autres champs de montant du produit ne l'acceptent pas.
    m_saisie_solde = ChampMontant::installer(m_ui->champ_solde_initial, m_erreur_solde, true);

    if (!creation) {
        m_ui->champ_nom->setText(m_existant.nom);
        // Le montant est affiche avec la meme fonction que partout (RT-02) : l'utilisateur
        // relit exactement ce qu'il a lu dans la liste.
        m_ui->champ_solde_initial->setText(formater_montant(m_existant.solde_initial));
    }

    connect(m_ui->bouton_annuler, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_ui->bouton_valider, &QPushButton::clicked, this, &DialogueCompte::valider);
    // Entree valide, Echap annule : le comportement attendu d'une boite de dialogue.
    m_ui->bouton_valider->setDefault(true);

    m_ui->champ_nom->setFocus();
    m_ui->champ_nom->selectAll();
}

DialogueCompte::~DialogueCompte()
{
    delete m_ui;
}

void DialogueCompte::effacer_erreurs()
{
    if (m_erreur_nom != nullptr) {
        m_erreur_nom->clear();
        m_erreur_nom->setVisible(false);
    }
    if (m_erreur_solde != nullptr) {
        m_erreur_solde->clear();
        m_erreur_solde->setVisible(false);
    }
}

void DialogueCompte::montrer_erreur(QLabel *etiquette, const QString &message)
{
    if (etiquette == nullptr) {
        return;
    }

    etiquette->setText(message);
    etiquette->setVisible(true);
}

void DialogueCompte::valider()
{
    effacer_erreurs();

    // Champ vide = compte a 0 (cas reel : un compte qu'on vient d'ouvrir). C'est la seule
    // valeur ou l'on accepte l'absence de frappe ; un « 0 » tape a la main reste un
    // montant nul, et il est accepte ici aussi -- un solde initial nul est legitime,
    // contrairement au montant d'une operation (voir le bilan C14, § 2).
    const QString texte_solde = m_ui->champ_solde_initial->text().trimmed();
    bool lisible = texte_solde.isEmpty();
    const qint64 solde = texte_solde.isEmpty() ? 0 : lire_montant(texte_solde, &lisible);
    if (!lisible) {
        // Le message est sous LE champ fautif, pas sous le formulaire (C3).
        montrer_erreur(m_erreur_solde, tr("Le solde initial doit être un montant valide."));
        m_ui->champ_solde_initial->setFocus();
        m_ui->champ_solde_initial->selectAll();
        return;
    }

    const QString nom = m_ui->champ_nom->text();
    const Resultat resultat = (m_existant.id == 0)
                                  ? m_service->creer(nom, solde)
                                  : [&]() {
                                        Compte modifie = m_existant;
                                        modifie.nom = nom;
                                        modifie.solde_initial = solde;
                                        return m_service->modifier(modifie);
                                    }();

    if (!resultat.est_succes()) {
        // Le message vient du service : l'interface ne reecrit aucune regle metier.
        // Toutes les regles de RM-C1 a RM-C3 portent sur le NOM (obligatoire, 50
        // caracteres, pas de doublon) : le message va donc sous le champ du nom.
        montrer_erreur(m_erreur_nom, resultat.message());
        m_ui->champ_nom->setFocus();
        m_ui->champ_nom->selectAll();
        return;
    }

    accept();
}
