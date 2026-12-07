// ----------------------------------------------------------------------------
// dialogue_categorie.cpp
// Role : implementation de dialogue_categorie.h.
// Module : M3 (categories), etage U   Auteur : Stane   Date : 03/12/2026
// ----------------------------------------------------------------------------
#include "dialogue_categorie.h"
#include "ui_dialogue_categorie.h"

#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "core/services/service_categorie.h"
#include "ui/composants.h"
#include "ui/theme.h"

DialogueCategorie::DialogueCategorie(ServiceCategorie *service, const Categorie &existante,
                                     QWidget *parent)
    : QDialog(parent)
    , m_ui(new Ui::DialogueCategorie)
    , m_service(service)
    , m_existante(existante)
{
    m_ui->setupUi(this);
    // On laisse la disposition calculer la hauteur exacte : une hauteur fixe de maquette
    // laisse une bande vide sous les boutons quand un message d'erreur apparait.
    m_ui->disposition_principale->setSizeConstraint(QLayout::SetFixedSize);

    const bool creation = m_existante.id == 0;
    setWindowTitle(creation ? tr("Nouvelle catégorie") : tr("Renommer la catégorie"));
    m_ui->bouton_valider->setText(creation ? tr("Créer") : tr("Enregistrer"));
    m_ui->etiquette_explication->setText(
        creation ? tr("Les catégories servent à ranger vos opérations. Un nom de 40 caractères "
                      "au plus, déjà utilisé par aucune autre catégorie.")
                 : tr("Le nouveau nom remplacera l'ancien partout : liste des opérations, "
                      "budgets et filtres."));

    Composants::habiller_bouton(m_ui->bouton_valider, Composants::Variante::Principal);
    Composants::habiller_bouton(m_ui->bouton_annuler, Composants::Variante::Secondaire);
    Theme::appliquer_variante(m_ui->etiquette_explication, QStringLiteral("etiquetteSecondaire"));

    // C3 : le message du service va SOUS le champ du nom, comme dans DialogueCompte.
    m_ui->etiquette_erreur->setVisible(false);
    m_erreur_nom = new QLabel(this);
    m_erreur_nom->setObjectName(QStringLiteral("erreurChamp"));
    m_erreur_nom->setWordWrap(true);
    m_erreur_nom->setVisible(false);

    auto *conteneur_nom = new QWidget(this);
    auto *disposition_nom = new QVBoxLayout(conteneur_nom);
    disposition_nom->setContentsMargins(0, 0, 0, 0);
    disposition_nom->setSpacing(0);
    m_ui->disposition_champs->removeWidget(m_ui->champ_nom);
    disposition_nom->addWidget(m_ui->champ_nom);
    disposition_nom->addWidget(m_erreur_nom);
    m_ui->disposition_champs->setWidget(0, QFormLayout::FieldRole, conteneur_nom);

    if (!creation) {
        m_ui->champ_nom->setText(m_existante.nom);
        m_ui->champ_nom->selectAll();
    }

    connect(m_ui->bouton_annuler, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_ui->bouton_valider, &QPushButton::clicked, this, &DialogueCategorie::valider);
    m_ui->bouton_valider->setDefault(true);

    m_ui->champ_nom->setFocus();
}

DialogueCategorie::~DialogueCategorie()
{
    delete m_ui;
}

void DialogueCategorie::montrer_erreur(const QString &message)
{
    m_erreur_nom->setText(message);
    m_erreur_nom->setVisible(true);
}

void DialogueCategorie::valider()
{
    m_erreur_nom->clear();
    m_erreur_nom->setVisible(false);

    const QString nom = m_ui->champ_nom->text();
    const Resultat resultat = (m_existante.id == 0) ? m_service->creer(nom)
                                                    : m_service->renommer(m_existante.id, nom);

    if (!resultat.est_succes()) {
        // Le message est celui du service, mot pour mot : l'interface ne reecrit aucune
        // regle de RM-K1 (vide, 40 caracteres, doublon).
        montrer_erreur(resultat.message());
        m_ui->champ_nom->setFocus();
        m_ui->champ_nom->selectAll();
        return;
    }

    // Le service a enregistre le nom NETTOYE (RM-K1) : c'est lui qu'on rend a la page, pas
    // ce que l'utilisateur a tape avec ses espaces.
    m_nom_enregistre = nom.trimmed();
    accept();
}
