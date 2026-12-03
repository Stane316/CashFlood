// ----------------------------------------------------------------------------
// dialogue_compte.cpp
// Role : implementation de dialogue_compte.h.
// Module : M2 (comptes), etape U3   Date : 02/12/2026
// ----------------------------------------------------------------------------
#include "dialogue_compte.h"
#include "ui_dialogue_compte.h"

#include <QPushButton>

#include "core/formatage_montant.h"
#include "core/services/service_compte.h"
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
    Theme::appliquer_variante(m_ui->bouton_valider, QStringLiteral("boutonPrincipal"));
    Theme::appliquer_variante(m_ui->etiquette_erreur, QStringLiteral("etiquetteErreur"));
    m_ui->etiquette_erreur->clear();

    if (!creation) {
        m_ui->champ_nom->setText(m_existant.nom);
        // Le montant est affiche avec la meme fonction que partout (RT-02) : l'utilisateur
        // relit exactement ce qu'il a lu dans la liste.
        m_ui->champ_solde_initial->setText(formater_montant(m_existant.solde_initial));
    } else {
        m_ui->champ_solde_initial->setText(QStringLiteral("0"));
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

void DialogueCompte::valider()
{
    bool lisible = false;
    const qint64 solde = lire_montant(m_ui->champ_solde_initial->text(), &lisible);
    if (!lisible) {
        m_ui->etiquette_erreur->setText(tr("Le solde initial doit être un montant valide."));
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
        m_ui->etiquette_erreur->setText(resultat.message());
        m_ui->champ_nom->setFocus();
        m_ui->champ_nom->selectAll();
        return;
    }

    accept();
}
