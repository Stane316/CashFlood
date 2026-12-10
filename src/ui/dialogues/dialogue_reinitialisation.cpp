// ----------------------------------------------------------------------------
// dialogue_reinitialisation.cpp
// Role : implementation de dialogue_reinitialisation.h.
// Module : M7 (reinitialisation et sauvegarde), etage U   Auteur : Stane   Date : 05/12/2026
// ----------------------------------------------------------------------------
#include "dialogue_reinitialisation.h"
#include "ui_dialogue_reinitialisation.h"

#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

#include "core/services/service_donnees.h"
#include "ui/composants.h"
#include "ui/dialogues/sauvegarde_base.h"
#include "ui/icones.h"
#include "ui/theme.h"

namespace
{
// « 1 compte », « 3 comptes » : en francais, 0 et 1 restent au singulier.
QString avec_pluriel(int nombre, const QString &singulier, const QString &pluriel)
{
    return QStringLiteral("%1 %2").arg(nombre).arg(nombre > 1 ? pluriel : singulier);
}
} // namespace

DialogueReinitialisation::DialogueReinitialisation(ServiceDonnees *service, QWidget *parent)
    : QDialog(parent)
    , m_ui(new Ui::DialogueReinitialisation)
    , m_service(service)
{
    m_ui->setupUi(this);

    // Le resume est calcule UNE fois, a l'ouverture : l'utilisateur confirme ce qu'il a vu.
    // S'il changeait pendant qu'il tape, il ne saurait plus ce qu'il confirme.
    const ServiceDonnees::Resume resume = m_service->resume();
    m_ui->etiquette_resume->setText(
        tr("Vous allez effacer définitivement :<br>• %1<br>• %2<br>• %3<br>• %4<br>• %5<br>• %6"
           "<br><br>Les catégories par défaut seront recréées.<br>Vos réglages sont conservés.")
            .arg(avec_pluriel(resume.comptes, tr("compte"), tr("comptes")),
                 avec_pluriel(resume.transactions, tr("transaction"), tr("transactions")),
                 avec_pluriel(resume.budgets, tr("budget"), tr("budgets")),
                 avec_pluriel(resume.categories, tr("catégorie"), tr("catégories")),
                 avec_pluriel(resume.objectifs_epargne, tr("objectif d'épargne"),
                              tr("objectifs d'épargne")),
                 avec_pluriel(resume.recurrences, tr("modèle de récurrence"),
                              tr("modèles de récurrence"))));

    m_ui->etiquette_consigne->setText(tr("Pour confirmer, tapez %1 :").arg(mot_confirmation()));
    m_ui->champ_confirmation->setPlaceholderText(mot_confirmation());

    // L'avertissement rouge et le bouton de secours sont des etats, pas des mises en page :
    // le texte est deja dans le .ui, seule son apparition depend de la case.
    Theme::appliquer_variante(m_ui->etiquette_avertissement, QStringLiteral("etiquetteErreur"));
    Theme::appliquer_variante(m_ui->etiquette_erreur, QStringLiteral("etiquetteErreur"));

    // C2 : les quatre boutons passent par le composant commun, comme sur les autres ecrans.
    Composants::habiller_bouton(m_ui->bouton_parcourir, Composants::Variante::Secondaire);
    Composants::habiller_bouton(m_ui->bouton_annuler, Composants::Variante::Secondaire);
    Composants::habiller_bouton(m_ui->bouton_sans_sauvegarde, Composants::Variante::Secondaire);
    Composants::habiller_bouton(m_ui->bouton_effacer, Composants::Variante::Danger,
                                Icones::Nom::Supprimer);

    m_ui->bouton_sans_sauvegarde->setVisible(false); // n'apparait qu'apres un echec de sauvegarde

    // Entree dans le champ ne doit JAMAIS declencher l'effacement : seul un clic le fait.
    // C'est un point de la fiche (U2) et il est verifie par un controle du harnais.
    m_ui->bouton_effacer->setAutoDefault(false);
    m_ui->bouton_effacer->setDefault(false);
    m_ui->bouton_sans_sauvegarde->setAutoDefault(false);
    m_ui->bouton_sans_sauvegarde->setDefault(false);
    m_ui->bouton_annuler->setDefault(true);

    connect(m_ui->case_sauvegarde, &QCheckBox::toggled, this,
            &DialogueReinitialisation::rafraichir_etat);
    connect(m_ui->champ_confirmation, &QLineEdit::textChanged, this,
            &DialogueReinitialisation::rafraichir_etat);
    connect(m_ui->bouton_parcourir, &QPushButton::clicked, this,
            &DialogueReinitialisation::parcourir);
    connect(m_ui->bouton_sans_sauvegarde, &QPushButton::clicked, this,
            &DialogueReinitialisation::effacer_sans_sauvegarde);

    // L'etat initial est calcule, pas suppose : on ne risque pas d'oublier un cas.
    rafraichir_etat();
}

DialogueReinitialisation::~DialogueReinitialisation()
{
    delete m_ui;
}

QString DialogueReinitialisation::mot_confirmation()
{
    return QStringLiteral("EFFACER");
}

void DialogueReinitialisation::definir_destination(const QString &chemin)
{
    m_destination = chemin;
    m_ui->champ_destination->setText(chemin);
    m_ui->etiquette_erreur->clear();
    rafraichir_etat();
}

void DialogueReinitialisation::parcourir()
{
    const QString chemin = SauvegardeBase::choisir_destination(this, m_service);
    if (!chemin.isEmpty()) {
        definir_destination(chemin);
    }
}

bool DialogueReinitialisation::peut_effacer() const
{
    // Majuscules ou minuscules, espaces autour : ce qui compte, c'est que l'utilisateur ait ecrit
    // le mot. La rigueur est dans le geste, pas dans la casse.
    const bool mot_correct = m_ui->champ_confirmation->text().trimmed().compare(
                                 mot_confirmation(), Qt::CaseInsensitive) == 0;
    const bool sauvegarde_ok = !m_ui->case_sauvegarde->isChecked() || !m_destination.isEmpty();
    return mot_correct && sauvegarde_ok;
}

void DialogueReinitialisation::rafraichir_etat()
{
    const bool avec_sauvegarde = m_ui->case_sauvegarde->isChecked();

    m_ui->champ_destination->setEnabled(avec_sauvegarde);
    m_ui->bouton_parcourir->setEnabled(avec_sauvegarde);
    m_ui->etiquette_avertissement->setVisible(!avec_sauvegarde);
    m_ui->bouton_effacer->setEnabled(peut_effacer());

    // Le bouton de secours n'a de sens que tant qu'une sauvegarde est demandee : decocher la case
    // le fait disparaitre, puisqu'il n'y a plus rien a « secourir ».
    if (!avec_sauvegarde) {
        m_ui->bouton_sans_sauvegarde->setVisible(false);
    }
    m_ui->bouton_sans_sauvegarde->setEnabled(peut_effacer());
}

void DialogueReinitialisation::accept()
{
    // Garde-fou : meme si le bouton etait active par erreur, on reverifie. Defense en profondeur.
    if (!peut_effacer()) {
        return;
    }

    const bool avec_sauvegarde = m_ui->case_sauvegarde->isChecked();
    const Resultat resultat = avec_sauvegarde ? m_service->reinitialiser(m_destination)
                                              : m_service->reinitialiser_sans_sauvegarde();

    if (!resultat.est_succes()) {
        m_ui->etiquette_erreur->setText(resultat.message());
        // Echec de sauvegarde : rien n'est efface. On propose le choix explicite d'effacer quand
        // meme, et c'est ce second geste qui fait la double confirmation (RM-D2).
        m_ui->bouton_sans_sauvegarde->setVisible(avec_sauvegarde);
        return; // pas de QDialog::accept() : la fenetre reste ouverte
    }

    m_ui->etiquette_erreur->clear();
    QDialog::accept();
}

void DialogueReinitialisation::effacer_sans_sauvegarde()
{
    if (!peut_effacer()) {
        return;
    }

    const Resultat resultat = m_service->reinitialiser_sans_sauvegarde();
    if (!resultat.est_succes()) {
        m_ui->etiquette_erreur->setText(resultat.message());
        return;
    }

    m_ui->etiquette_erreur->clear();
    QDialog::accept();
}
