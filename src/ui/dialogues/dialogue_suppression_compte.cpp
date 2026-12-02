// ----------------------------------------------------------------------------
// dialogue_suppression_compte.cpp
// Role : implementation de dialogue_suppression_compte.h.
// Module : M2 (comptes), etape U3   Date : 02/12/2026
// ----------------------------------------------------------------------------
#include "dialogue_suppression_compte.h"
#include "ui_dialogue_suppression_compte.h"

#include <QPushButton>

#include "core/donnees/depot_transaction.h"
#include "core/services/service_compte.h"
#include "core/texte.h"
#include "ui/theme.h"

DialogueSuppressionCompte::DialogueSuppressionCompte(ServiceCompte *service,
                                                     DepotTransaction *transactions,
                                                     const Compte &compte,
                                                     QWidget *parent)
    : QDialog(parent)
    , m_ui(new Ui::DialogueSuppressionCompte)
    , m_service(service)
    , m_compte(compte)
    , m_nombre_transactions(transactions->compter_par_compte(compte.id))
{
    m_ui->setupUi(this);
    // La maquette reserve une hauteur fixe ; on laisse la disposition calculer la taille
    // exacte du dialogue, sinon une bande vide apparait sous les boutons.
    m_ui->disposition_principale->setSizeConstraint(QLayout::SetFixedSize);

    setWindowTitle(tr("Supprimer le compte"));
    Theme::appliquer_variante(m_ui->bouton_supprimer, QStringLiteral("boutonDanger"));
    Theme::appliquer_variante(m_ui->etiquette_avertissement, QStringLiteral("titrePage"));
    Theme::appliquer_variante(m_ui->etiquette_consequence, QStringLiteral("sousTitrePage"));

    m_ui->etiquette_avertissement->setText(
        tr("Le compte « %1 » va être supprimé.").arg(m_compte.nom));

    // On annonce la consequence AVANT d'agir : c'est tout l'objet de cette fenetre.
    if (m_nombre_transactions == 0) {
        m_ui->etiquette_consequence->setText(
            tr("Ce compte ne contient aucune transaction : rien d'autre ne sera supprimé."));
    } else if (m_nombre_transactions == 1) {
        m_ui->etiquette_consequence->setText(
            tr("Il contient 1 transaction : elle sera supprimée avec lui. "
               "Cette action est définitive."));
    } else {
        m_ui->etiquette_consequence->setText(
            tr("Il contient %1 transactions : elles seront supprimées avec lui. "
               "Cette action est définitive.").arg(m_nombre_transactions));
    }

    m_ui->etiquette_confirmation->setText(
        tr("Tapez le nom du compte pour confirmer :"));

    connect(m_ui->champ_nom_confirmation, &QLineEdit::textChanged,
            this, &DialogueSuppressionCompte::verifier_saisie);
    connect(m_ui->bouton_annuler, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_ui->bouton_supprimer, &QPushButton::clicked, this, &DialogueSuppressionCompte::supprimer);

    verifier_saisie();
    m_ui->champ_nom_confirmation->setFocus();
}

DialogueSuppressionCompte::~DialogueSuppressionCompte()
{
    delete m_ui;
}

void DialogueSuppressionCompte::verifier_saisie()
{
    // Comparaison sans casse ni accents (outil commun du projet) : taper « wave » pour un
    // compte nomme « Wave » est une confirmation valable, taper autre chose n'en est pas une.
    const bool correspond = Texte::egales_sans_casse_ni_accents(
        m_ui->champ_nom_confirmation->text().trimmed(), m_compte.nom);

    m_ui->bouton_supprimer->setEnabled(correspond);
}

void DialogueSuppressionCompte::supprimer()
{
    const Resultat resultat = m_service->supprimer(m_compte.id);
    if (!resultat.est_succes()) {
        m_ui->etiquette_confirmation->setText(resultat.message());
        return;
    }

    accept();
}
