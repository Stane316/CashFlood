// ----------------------------------------------------------------------------
// dialogue_parametres.cpp
// Role : implementation de dialogue_parametres.h.
// Module : M5 (budgets et reglages), etage U   Auteur : Stane   Date : 03/12/2026
// ----------------------------------------------------------------------------
#include "dialogue_parametres.h"
#include "ui_dialogue_parametres.h"

#include <QPushButton>

#include "core/services/service_parametres.h"
#include "ui/theme.h"

DialogueParametres::DialogueParametres(ServiceParametres *service, QWidget *parent)
    : QDialog(parent)
    , m_ui(new Ui::DialogueParametres)
    , m_service(service)
{
    m_ui->setupUi(this);

    // Les bornes viennent du service (une seule source de verite) : si la regle change, le
    // champ suit sans toucher a l'interface.
    m_ui->compteur_jour->setRange(ServiceParametres::JOUR_DEBUT_MIN,
                               ServiceParametres::JOUR_DEBUT_MAX);
    m_ui->compteur_jour->setValue(m_service->jour_debut_mois());
    // Deux chiffres et les deux fleches du compteur : trop etroit, Qt les coupe et le champ
    // ressemble a un champ de texte (constate sur la capture du 03/12).
    m_ui->compteur_jour->setMinimumWidth(110);

    // Les libelles standard de Qt sont en anglais tant qu'aucune traduction n'est chargee :
    // on les met en francais ici (C10 du chantier M8-U).
    m_ui->boutons->button(QDialogButtonBox::Save)->setText(tr("Enregistrer"));
    m_ui->boutons->button(QDialogButtonBox::Cancel)->setText(tr("Annuler"));

    // Un message d'erreur ne doit jamais etre invisible : la couleur vient du theme, pas d'un
    // #c0392b recopie dans la fiche.
    Theme::appliquer_variante(m_ui->etiquette_erreur, QStringLiteral("etiquetteErreur"));
    m_ui->etiquette_erreur->clear();

    connect(m_ui->boutons, &QDialogButtonBox::accepted, this, &DialogueParametres::accept);
    connect(m_ui->boutons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

DialogueParametres::~DialogueParametres()
{
    delete m_ui;
}

void DialogueParametres::accept()
{
    const Resultat resultat = m_service->definir_jour_debut_mois(m_ui->compteur_jour->value());
    if (!resultat.est_succes()) {
        m_ui->etiquette_erreur->setText(resultat.message());
        return; // pas de QDialog::accept() : la fenetre reste ouverte
    }
    QDialog::accept();
}
