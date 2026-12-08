// ----------------------------------------------------------------------------
// page_reglages.cpp
// Role : implementation de page_reglages.h.
// Module : M5 (budgets et reglages), etage U   Auteur : Stane   Date : 05/12/2026
// ----------------------------------------------------------------------------
#include "page_reglages.h"
#include "ui_page_reglages.h"

#include <QDate>
#include <QEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QSpinBox>

#include "core/modele/periode_budgetaire.h"
#include "core/services/service_budget.h"
#include "core/services/service_donnees.h"
#include "core/services/service_parametres.h"
#include "ui/composants.h"
#include "ui/dialogues/dialogue_reinitialisation.h"
#include "ui/dialogues/sauvegarde_base.h"
#include "ui/icones.h"
#include "ui/retours.h"
#include "ui/theme.h"

namespace
{
// « 1er » plutot que « 1 » : la phrase « le mois commence le 1er du mois » se lit d'un trait.
QString jour_en_toutes_lettres(int jour)
{
    return jour == 1 ? QStringLiteral("1er") : QString::number(jour);
}

QString format_date(const QDate &date)
{
    return QLocale(QLocale::French).toString(date, QStringLiteral("d MMMM yyyy"));
}
} // namespace

PageReglages::PageReglages(ServiceParametres *service_parametres, ServiceBudget *service_budget,
                           ServiceDonnees *service_donnees, QWidget *parent)
    : QWidget(parent)
    , m_ui(new Ui::PageReglages)
    , m_service_parametres(service_parametres)
    , m_service_budget(service_budget)
    , m_service_donnees(service_donnees)
{
    m_ui->setupUi(this);

    // S8b : la page mesure maintenant 1 036 px de large et les paragraphes d'explication
    // couraient sur toute cette largeur (plus de 110 caracteres par ligne, deux fois la
    // limite de lecture confortable). On borne le texte, pas les champs : les commandes
    // gardent leur place a droite.
    // Le grand espace vertical entre les deux sections a disparu (il separait deux reglages
    // qui se lisent a la suite). Pour que la place libre tombe EN BAS et ne se reparte pas
    // entre les libelles — sans ce ressort, chaque titre passait de 18 a 41 px de haut —, on
    // pose un ressort terminal.
    m_ui->disposition_principale->addStretch(1);

    const int LARGEUR_LECTURE = 760;
    for (QLabel *paragraphe : {m_ui->etiquette_explication, m_ui->etiquette_explication_donnees,
                               m_ui->etiquette_note, m_ui->etiquette_apercu}) {
        paragraphe->setMaximumWidth(LARGEUR_LECTURE);
    }

    Theme::appliquer_variante(m_ui->etiquette_section_periode, QStringLiteral("titreSection"));
    Theme::appliquer_variante(m_ui->etiquette_explication, QStringLiteral("etiquetteSecondaire"));
    Theme::appliquer_variante(m_ui->etiquette_apercu, QStringLiteral("etiquetteSecondaire"));
    Theme::appliquer_variante(m_ui->etiquette_etat, QStringLiteral("etiquetteSecondaire"));
    Theme::appliquer_variante(m_ui->etiquette_note, QStringLiteral("etiquetteSecondaire"));
    Theme::appliquer_variante(m_ui->etiquette_section_donnees, QStringLiteral("titreSection"));
    Theme::appliquer_variante(m_ui->etiquette_explication_donnees,
                              QStringLiteral("etiquetteSecondaire"));

    // La borne haute est celle du service, pas un 28 recopie : une seule verite (RT-15).
    m_ui->compteur_jour->setRange(ServiceParametres::JOUR_DEBUT_MIN,
                               ServiceParametres::JOUR_DEBUT_MAX);

    // C2 : le bouton vient du composant commun, comme partout ailleurs.
    Composants::habiller_bouton(m_ui->bouton_enregistrer, Composants::Variante::Principal,
                                Icones::Nom::Succes);
    // M7-U : les deux gestes sur les donnees. La sauvegarde est secondaire (elle ne detruit
    // rien) ; la remise a zero est en variante danger, comme toutes les actions destructrices,
    // et sa double confirmation est dans le dialogue, pas ici.
    Composants::habiller_bouton(m_ui->bouton_sauvegarder, Composants::Variante::Secondaire,
                                Icones::Nom::Succes);
    Composants::habiller_bouton(m_ui->bouton_reinitialiser, Composants::Variante::Danger,
                                Icones::Nom::Supprimer);

    // C5 : le retour d'action se place sous l'en-tete de la page et s'efface seul.
    m_message = new MessageAction(this);
    m_ui->disposition_principale->insertWidget(0, m_message);
    m_message->setVisible(false);

    // Entree, dans ce champ, veut dire « Enregistrer » (critere 8) : la page est un QWidget, le
    // bouton par defaut de Qt ne joue donc pas, c'est ce filtre qui porte la regle.
    m_ui->compteur_jour->installEventFilter(this);

    connect(m_ui->compteur_jour, QOverload<int>::of(&QSpinBox::valueChanged), this,
            &PageReglages::previsualiser);
    connect(m_ui->bouton_enregistrer, &QPushButton::clicked, this, &PageReglages::enregistrer);
    connect(m_ui->bouton_sauvegarder, &QPushButton::clicked, this,
            &PageReglages::sauvegarder_base);
    connect(m_ui->bouton_reinitialiser, &QPushButton::clicked, this,
            &PageReglages::reinitialiser_donnees);
    // Une remise a zero change le nombre de budgets : la phrase d'avertissement doit suivre.
    connect(m_service_donnees, &ServiceDonnees::donnees_reinitialisees, this,
            &PageReglages::recharger);

    // RT-17 : l'abonnement est pose UNE fois, ici. Si le jour change ailleurs (le dialogue
    // de la page des budgets), cette page se remet a jour toute seule.
    connect(m_service_parametres, &ServiceParametres::parametres_modifies, this,
            &PageReglages::recharger);

    recharger();
}

PageReglages::~PageReglages()
{
    delete m_ui;
}

void PageReglages::recharger()
{
    m_jour_enregistre = m_service_parametres->jour_debut_mois();

    // Pas de signal pendant la remise en place : sinon previsualiser() repeint un apercu
    // identique et le bouton clignote pour rien.
    const bool bloquait = m_ui->compteur_jour->blockSignals(true);
    m_ui->compteur_jour->setValue(m_jour_enregistre);
    m_ui->compteur_jour->blockSignals(bloquait);

    previsualiser();
}

void PageReglages::previsualiser()
{
    const int jour = m_ui->compteur_jour->value();
    const PeriodeBudgetaire periode = PeriodeBudgetaire::contenant(QDate::currentDate(), jour);

    m_ui->etiquette_apercu->setText(
        tr("Avec un mois qui commence le %1, la période en cours irait du %2 au %3.")
            .arg(jour_en_toutes_lettres(jour), format_date(periode.debut()),
                 format_date(periode.fin())));

    const bool modifie = jour != m_jour_enregistre;
    m_ui->bouton_enregistrer->setEnabled(modifie);

    if (!modifie) {
        m_ui->etiquette_etat->setText(tr("Réglage enregistré : le %1 du mois.")
                                      .arg(jour_en_toutes_lettres(jour)));
        return;
    }

    // Deux cas se distinguent a l'ecran : le premier reglage, et la modification. Le second
    // deplace des plafonds deja poses, et l'utilisateur doit le savoir avant de cliquer.
    const int nombre_budgets = m_service_budget ? m_service_budget->lister().size() : 0;
    if (nombre_budgets == 0) {
        m_ui->etiquette_etat->setText(
            tr("Réglage enregistré : le %1 du mois. Celui que vous venez de saisir n'est pas "
               "encore pris en compte.")
                .arg(jour_en_toutes_lettres(m_jour_enregistre)));
    } else {
        m_ui->etiquette_etat->setText(
            tr("Réglage enregistré : le %1 du mois. Changer le jour déplacera les périodes de "
               "vos %2 budget(s) déjà posés.")
                .arg(jour_en_toutes_lettres(m_jour_enregistre))
                .arg(nombre_budgets));
    }
}

void PageReglages::enregistrer()
{
    const int jour = m_ui->compteur_jour->value();
    const Resultat resultat = m_service_parametres->definir_jour_debut_mois(jour);

    if (!resultat.est_succes()) {
        // Le service refuse (jour hors bornes) : on le dit, on n'efface pas la saisie, et on
        // ne touche a rien d'autre.
        m_message->afficher(resultat.message(), MessageAction::Type::Erreur);
        return;
    }

    // parametres_modifies() a deja remis la page d'aplomb (abonnement ci-dessus) ; on ne
    // reecrit donc pas l'etat ici, on se contente de confirmer.
    m_message->afficher(tr("Le mois commence maintenant le %1.").arg(jour_en_toutes_lettres(jour)),
                        MessageAction::Type::Succes);
}

void PageReglages::sauvegarder_base()
{
    // Le dialogue systeme, le nom propose et le message de fin viennent tous de SauvegardeBase :
    // la page, le dialogue de remise a zero et (bientot) le menu Fichier font le MEME geste.
    SauvegardeBase::sauvegarder_avec_dialogue(m_service_donnees, this);
}

void PageReglages::reinitialiser_donnees()
{
    DialogueReinitialisation dialogue(m_service_donnees, this);

    // La fenetre peut rester ouverte (sauvegarde impossible) : exec() ne rend la main qu'une
    // fois la question tranchee, et le message ne s'affiche que si des donnees sont parties.
    if (dialogue.exec() != QDialog::Accepted) {
        return;
    }

    m_message->afficher(tr("Vos données ont été effacées. Les catégories par défaut ont été "
                           "recréées."),
                        MessageAction::Type::Succes);
}

void PageReglages::action_principale()
{
    // Ctrl+N enregistre le reglage : c'est la seule action de cet ecran, et elle est sans
    // danger. Le bouton reste la voie normale (il est inactif quand rien n'a change) ; ce slot
    // suit exactement la meme regle, puisque c'est le bouton qui decide.
    if (m_ui->bouton_enregistrer->isEnabled()) {
        enregistrer();
    }
}

void PageReglages::supprimer_ligne()
{
    // Rien a supprimer ici : le slot existe pour que le contrat soit le meme partout.
}

void PageReglages::rafraichir_affichage()
{
    recharger();
}

void PageReglages::effacer_filtres()
{
    // Cette page n'a pas de filtre : le geste n'a rien a faire.
}

bool PageReglages::eventFilter(QObject *objet, QEvent *evenement)
{
    // Entree dans le champ du jour = « Enregistrer », a la meme condition que le bouton.
    // Un QSpinBox rend la touche non consommee (il se contente de lire sa saisie) : le filtre
    // la voit donc passer, et c'est ici qu'on decide de son sens une fois pour toutes.
    if (objet == m_ui->compteur_jour && evenement->type() == QEvent::KeyPress) {
        const int touche = static_cast<QKeyEvent *>(evenement)->key();
        if (touche == Qt::Key_Return || touche == Qt::Key_Enter) {
            action_principale();
            return true;
        }
    }
    return QWidget::eventFilter(objet, evenement);
}
