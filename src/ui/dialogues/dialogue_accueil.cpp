// ----------------------------------------------------------------------------
// dialogue_accueil.cpp
// Rôle : implémentation et vérification du sprint S09.
// Module : S09   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
#include "dialogue_accueil.h"
#include "ui_dialogue_accueil.h"
#include <QPushButton>
DialogueAccueil::DialogueAccueil(ServiceParametres *parametres, QWidget *parent)
    : QDialog(parent), m_ui(new Ui::DialogueAccueil)
{
    m_ui->setupUi(this);
    if (parametres) {
        m_ui->compteur_jour->setValue(parametres->jour_debut_mois());
        const auto preference = parametres->preference_theme();
        m_ui->liste_deroulante_theme->setCurrentIndex(preference == ServiceParametres::PreferenceTheme::Sombre ? 1 :
                                    preference == ServiceParametres::PreferenceTheme::Systeme ? 2 : 0);
    }
    connect(m_ui->bouton_creer, &QPushButton::clicked, this, [this]() { done(Creer); });
    connect(m_ui->bouton_exemple, &QPushButton::clicked, this, [this]() { done(Exemple); });
    connect(m_ui->bouton_passer, &QPushButton::clicked, this, &QDialog::reject);
}
DialogueAccueil::~DialogueAccueil() { delete m_ui; }
int DialogueAccueil::jour() const { return m_ui->compteur_jour->value(); }
ServiceParametres::PreferenceTheme DialogueAccueil::preference() const
{
    switch (m_ui->liste_deroulante_theme->currentIndex()) {
    case 1: return ServiceParametres::PreferenceTheme::Sombre;
    case 2: return ServiceParametres::PreferenceTheme::Systeme;
    default: return ServiceParametres::PreferenceTheme::Clair;
    }
}
PlanDemo::Profil DialogueAccueil::profil() const
{
    switch (m_ui->liste_deroulante_profil->currentIndex()) {
    case 1: return PlanDemo::Profil::Depensier;
    case 2: return PlanDemo::Profil::Epargnant;
    default: return PlanDemo::Profil::Equilibre;
    }
}
