// ----------------------------------------------------------------------------
// dialogue_suppression_categorie.cpp
// Role : implementation de dialogue_suppression_categorie.h.
// Module : M3 (categories), etage U   Auteur : Stane   Date : 03/12/2026
// ----------------------------------------------------------------------------
#include "dialogue_suppression_categorie.h"
#include "ui_dialogue_suppression_categorie.h"

#include <QLabel>
#include <QPushButton>

#include "core/services/service_categorie.h"
#include "ui/composants.h"
#include "ui/theme.h"

DialogueSuppressionCategorie::DialogueSuppressionCategorie(ServiceCategorie *service,
                                                           const Categorie &categorie,
                                                           int nombre_transactions,
                                                           QWidget *parent)
    : QDialog(parent)
    , m_ui(new Ui::DialogueSuppressionCategorie)
    , m_service(service)
    , m_categorie(categorie)
{
    m_ui->setupUi(this);
    m_ui->disposition_principale->setSizeConstraint(QLayout::SetFixedSize);

    m_ui->etiquette_titre->setText(tr("Supprimer « %1 » ?").arg(m_categorie.nom));

    // Le message dit EXACTEMENT ce qui va se passer, avec le nombre : c'est la recette R6
    // de la fiche M3 (« le message donne le nombre »). Le zero a sa propre phrase : annoncer
    // « les 0 opérations » serait ridicule et ferait douter de l'application.
    if (nombre_transactions == 0) {
        m_ui->etiquette_consequence->setText(
            tr("Aucune opération n'est rangée dans cette catégorie : elle peut être supprimée "
               "sans rien déplacer."));
    } else if (nombre_transactions == 1) {
        m_ui->etiquette_consequence->setText(
            tr("L'opération rangée dans cette catégorie sera déplacée vers « Divers ». Aucune "
               "opération n'est perdue : elle change seulement de catégorie, et vous pourrez "
               "la reclasser plus tard."));
    } else {
        m_ui->etiquette_consequence->setText(
            tr("Les %1 opérations de cette catégorie seront déplacées vers « Divers ». Aucune "
               "opération n'est perdue : elles changent seulement de catégorie, et vous pourrez "
               "les reclasser plus tard.")
                .arg(nombre_transactions));
    }

    Theme::appliquer_variante(m_ui->etiquette_titre, QStringLiteral("sousTitrePage"));
    Theme::appliquer_variante(m_ui->etiquette_consequence, QStringLiteral("etiquetteSecondaire"));
    Theme::appliquer_variante(m_ui->etiquette_erreur, QStringLiteral("etiquetteErreur"));
    m_ui->etiquette_erreur->setVisible(false);

    // « Conserver » d'abord (action sans risque a gauche), « Supprimer » en rouge a droite.
    Composants::habiller_bouton(m_ui->bouton_annuler, Composants::Variante::Secondaire);
    Composants::habiller_bouton(m_ui->bouton_supprimer, Composants::Variante::Danger);

    connect(m_ui->bouton_annuler, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_ui->bouton_supprimer, &QPushButton::clicked, this,
            &DialogueSuppressionCategorie::supprimer);

    // Le bouton dangereux n'est PAS celui par defaut : une touche Entree par reflexe ne doit
    // pas supprimer une categorie. C'est la meme precaution que pour la suppression d'un compte.
    m_ui->bouton_annuler->setDefault(true);
    m_ui->bouton_annuler->setFocus();
}

DialogueSuppressionCategorie::~DialogueSuppressionCategorie()
{
    delete m_ui;
}

void DialogueSuppressionCategorie::supprimer()
{
    const Resultat resultat = m_service->supprimer(m_categorie.id);
    if (!resultat.est_succes()) {
        // Le refus du service s'affiche ICI, sans fermer : l'utilisateur garde la main et
        // comprend ce qui bloque (par exemple « Divers » introuvable).
        m_ui->etiquette_erreur->setText(resultat.message());
        m_ui->etiquette_erreur->setVisible(true);
        m_ui->bouton_supprimer->setEnabled(false);
        return;
    }

    accept();
}
