// ----------------------------------------------------------------------------
// page_reglages.cpp
// Rôle    : implementation de page_reglages.h — refonte du 10/12/2026 (sprint 05).
// Module  : M5 (budgets et réglages), étage U   Auteur : Stane   Date : 10/12/2026
//
// LA COMPOSITION, ET CE QUI LA JUSTIFIE
//   Cinq cartes, lues dans cet ordre : Apparence, Période budgétaire, Données, À propos,
//   puis — à part, en bas, avec une bordure rouge — la Zone sensible.
//
//   Pourquoi cet ordre : on personnalise d'abord ce qu'on VOIT (l'apparence est ce que
//   l'utilisateur vient chercher le plus souvent), puis ce qui CHANGE LE CALCUL (le jour de
//   début, qui déplace les périodes de budget), puis ce qui touche aux FICHIERS (sauvegarde,
//   export), puis ce qui ne sert qu'en cas de besoin (à propos). Les gestes irréversibles
//   sont les seuls à être séparés du reste, et les seuls à porter du rouge.
//
//   Deux colonnes à partir de 1080 px de large (Apparence + Données en haut, Période + À
//   propos en dessous), une seule en dessous. Le seuil n'est pas décoratif : à 960 px de
//   fenêtre, deux colonnes donnaient 430 px par carte, ce qui cassait les explications en
//   cinq lignes et faisait passer la zone sensible sous la ligne de flottaison.
// ----------------------------------------------------------------------------
#include "page_reglages.h"
#include "ui_page_reglages.h"

#include <QCoreApplication>
#include <QDate>
#include <QEvent>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>

#include "core/modele/periode_budgetaire.h"
#include "core/services/service_budget.h"
#include "core/services/service_donnees.h"
#include "core/services/service_parametres.h"
#include "ui/composants.h"
#include "ui/dialogues/dialogue_reinitialisation.h"
#include "ui/dialogues/sauvegarde_base.h"
#include "ui/icones.h"
#include "ui/jetons.h"
#include "ui/retours.h"
#include "ui/theme.h"

namespace
{
// La largeur de lecture du produit : au-delà, une ligne de texte devient pénible à suivre.
const int LARGEUR_LECTURE = 760;

// Le seuil du passage à deux colonnes. Mesuré : en dessous de 1080 px de page, deux cartes
// côte à côte laissent moins de 480 px de texte, et les explications de la carte Données
// passent de deux à cinq lignes — la page grandit alors de 90 px, ce qui annule le bénéfice.
const int SEUIL_DEUX_COLONNES = 1080;

// « 1er » plutôt que « 1 » : la phrase « le mois commence le 1er du mois » se lit d'un trait.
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

    // ---------------------------------------------------------------------
    // 1. On récupère les widgets du .ui et on défait sa disposition.
    //    Les 13 .ui sont interdits : la page se recompose donc en code, autour des MÊMES
    //    widgets, avec les mêmes noms d'objet (les tests et la recette les nomment).
    // ---------------------------------------------------------------------
    if (QLayout *ancienne = layout()) {
        QLayoutItem *element = nullptr;
        while ((element = ancienne->takeAt(0)) != nullptr) {
            if (QWidget *widget = element->widget()) {
                widget->setParent(this);   // reste enfant de la page, sort de la disposition
            }
            delete element;                // détruit aussi les sous-dispositions
        }
        delete ancienne;
    }

    // ---------------------------------------------------------------------
    // 2. Le squelette : une grille de cartes, sans zone de défilement.
    //    À 960 x 600 il reste 341 px pour la page entière. Cinq cartes empilées en
    //    demandent plus de 1 000 : la réponse n'est pas de faire défiler la page (une page
    //    qui défile sous un dock fixe cache ses propres réglages), c'est de la replier en
    //    trois colonnes compactes — mesure du 10/12 : 300 px de haut, tout est visible.
    // ---------------------------------------------------------------------
    auto *racine = new QVBoxLayout(this);
    racine->setContentsMargins(0, 0, 0, 0);
    racine->setSpacing(0);

    m_contenu = new QWidget(this);
    m_contenu->setObjectName(QStringLiteral("contenu_reglages"));
    m_grille = new QGridLayout(m_contenu);
    m_grille->setContentsMargins(0, 0, 0, 0);
    m_grille->setHorizontalSpacing(Jetons::Espace::l);
    m_grille->setVerticalSpacing(Jetons::Espace::m);
    racine->addWidget(m_contenu);

    // ---------------------------------------------------------------------
    // 3. Le message d'action (C5), en tête de page.
    // ---------------------------------------------------------------------
    m_message = new MessageAction(m_contenu);
    m_message->setVisible(false);
    m_grille->addWidget(m_message, 0, 0, 1, 2);

    // ---------------------------------------------------------------------
    // 4. Carte « Apparence ».
    // ---------------------------------------------------------------------
    {
        QVBoxLayout *colonne = nullptr;
        m_carte_apparence = creer_carte(
            tr("Apparence"),
            tr("Le changement s'applique immédiatement et il est conservé."),
            &colonne);

        // Une GRILLE, et non une rangée : en fenêtre étroite les trois choix s'empilent
        // (une vignette de 84 px ne se comprime pas dans 80 px de large). Une seule
        // grille suffit aux deux dispositions, on déplace les cartes au lieu de refaire
        // des dispositions.
        m_rangee_choix = new QGridLayout;
        m_rangee_choix->setContentsMargins(0, 0, 0, 0);
        m_rangee_choix->setSpacing(Jetons::Espace::m);

        QWidget *carte = m_carte_apparence;
        m_choix_systeme = new ChoixTheme(
            Apparence::Systeme, tr("Système"),
            tr("Suit le réglage clair / sombre de Windows."),
            carte);
        m_choix_systeme->setObjectName(QStringLiteral("choix_apparence_systeme"));
        m_choix_clair = new ChoixTheme(
            Apparence::Clair, tr("Clair"),
            tr("Fond clair, surfaces blanches."),
            carte);
        m_choix_clair->setObjectName(QStringLiteral("choix_apparence_clair"));
        m_choix_sombre = new ChoixTheme(
            Apparence::Sombre, tr("Sombre"),
            tr("Fond bleu nuit, surfaces profondes."),
            carte);
        m_choix_sombre->setObjectName(QStringLiteral("choix_apparence_sombre"));

        int rang = 0;
        for (ChoixTheme *choix : {m_choix_systeme, m_choix_clair, m_choix_sombre}) {
            connect(choix, &QAbstractButton::clicked, this, &PageReglages::choisir_apparence);
            m_rangee_choix->addWidget(choix, 0, rang);
            m_rangee_choix->setColumnStretch(rang, 1);
            ++rang;
        }
        colonne->addLayout(m_rangee_choix);

        m_etat_apparence = new QLabel(m_carte_apparence);
        m_etat_apparence->setObjectName(QStringLiteral("etat_apparence"));
        m_etat_apparence->setWordWrap(true);
        Theme::appliquer_variante(m_etat_apparence, QStringLiteral("etiquetteSecondaire"));
        colonne->addWidget(m_etat_apparence);

        m_grille->addWidget(m_carte_apparence, 1, 0);
    }

    // ---------------------------------------------------------------------
    // 5. Carte « Période budgétaire » — le contenu du .ui, replacé.
    // ---------------------------------------------------------------------
    {
        QVBoxLayout *colonne = nullptr;
        m_carte_periode = creer_carte(
            tr("Période budgétaire"),
            tr("Un budget se suit sur une période qui recommence chaque mois, au jour que "
               "vous choisissez : le 1 pour un mois calendaire, le 25 si votre salaire tombe "
               "le 25."),
            &colonne);

        // Une GRILLE, pour la même raison que les choix d'apparence : en colonne étroite le
        // bouton descend sous la ligne de saisie au lieu d'être rogné.
        m_ligne_periode = new QGridLayout;
        m_ligne_periode->setContentsMargins(0, 0, 0, 0);
        m_ligne_periode->setHorizontalSpacing(Jetons::Espace::s);
        m_ligne_periode->setVerticalSpacing(Jetons::Espace::s);
        m_ligne_periode->addWidget(m_ui->etiquette_jour, 0, 0);
        m_ligne_periode->addWidget(m_ui->compteur_jour, 0, 1);
        m_ligne_periode->addWidget(m_ui->etiquette_du_mois, 0, 2);
        m_ligne_periode->addWidget(m_ui->bouton_enregistrer, 0, 4);
        m_ligne_periode->setColumnStretch(3, 1);
        colonne->addLayout(m_ligne_periode);

        colonne->addWidget(m_ui->etiquette_apercu);
        colonne->addWidget(m_ui->etiquette_etat);

        m_grille->addWidget(m_carte_periode, 2, 0);
    }

    // ---------------------------------------------------------------------
    // 6. Carte « Données » — sauvegarde et export, jamais la remise à zéro.
    // ---------------------------------------------------------------------
    {
        QVBoxLayout *colonne = nullptr;
        m_carte_donnees = creer_carte(
            tr("Données et sauvegardes"),
            tr("Vos données vivent dans un seul fichier sur cet ordinateur. La sauvegarde en "
               "enregistre une copie complète à l'endroit que vous choisissez ; l'export "
               "écrit vos opérations dans un tableur."),
            &colonne);

        m_resume_base = new QLabel(m_carte_donnees);
        m_resume_base->setObjectName(QStringLiteral("resume_base"));
        m_resume_base->setWordWrap(true);
        Theme::appliquer_variante(m_resume_base, QStringLiteral("etiquetteSecondaire"));
        colonne->addWidget(m_resume_base);

        m_ligne_donnees = new QGridLayout;
        m_ligne_donnees->setContentsMargins(0, 0, 0, 0);
        m_ligne_donnees->setHorizontalSpacing(Jetons::Espace::s);
        m_ligne_donnees->setVerticalSpacing(Jetons::Espace::s);
        m_ligne_donnees->addWidget(m_ui->bouton_sauvegarder, 0, 0);

        // L'export n'existait que dans le menu Fichier et sur la page Transactions. Il est
        // ici parce que c'est un geste de DONNÉES, et il passe par la MÊME commande que le
        // menu : la page ne fait qu'émettre `export_demande` (aucun second moteur).
        m_bouton_exporter = new QPushButton(tr("Exporter les opérations (CSV)…"),
                                            m_carte_donnees);
        m_bouton_exporter->setObjectName(QStringLiteral("bouton_exporter"));
        Composants::habiller_bouton(m_bouton_exporter, Composants::Variante::Secondaire,
                                    Icones::Nom::Exporter);
        connect(m_bouton_exporter, &QPushButton::clicked, this, &PageReglages::export_demande);
        m_ligne_donnees->addWidget(m_bouton_exporter, 0, 1);
        m_bouton_importer = new QPushButton(tr("Importer des opérations (CSV)…"), m_carte_donnees);
        m_bouton_importer->setObjectName(QStringLiteral("bouton_importer_csv"));
        Composants::habiller_bouton(m_bouton_importer, Composants::Variante::Secondaire,
                                    Icones::Nom::Importer);
        connect(m_bouton_importer, &QPushButton::clicked, this, &PageReglages::import_demande);
        m_ligne_donnees->addWidget(m_bouton_importer, 1, 0);
        m_ligne_donnees->setColumnStretch(2, 1);
        colonne->addLayout(m_ligne_donnees);

        // La note du .ui est RÉUTILISÉE, avec un texte vrai : l'ancien annonçait que ces
        // actions « figureront aussi dans le menu Fichier », ce qui est fait depuis M8.
        m_ui->etiquette_note->setText(
            tr("L'export CSV emporte les opérations telles qu'elles sont filtrées sur la "
               "page Transactions. La sauvegarde, elle, copie toute la base."));
        colonne->addWidget(m_ui->etiquette_note);

        m_grille->addWidget(m_carte_donnees, 1, 1);
    }

    // ---------------------------------------------------------------------
    // 7. Carte « À propos » — discrète, et sans chemin mis en avant.
    // ---------------------------------------------------------------------
    {
        QVBoxLayout *colonne = nullptr;
        m_carte_propos = creer_carte(
            tr("À propos"),
            QString(),
            &colonne);

        const QString version = QCoreApplication::applicationVersion().isEmpty()
                                    ? tr("version de développement")
                                    : QCoreApplication::applicationVersion();
        ligne_information(colonne, tr("Logiciel"), QStringLiteral("Ca$hfl00d"));
        ligne_information(colonne, tr("Version"), version);

        m_version_schema = ligne_information(colonne, tr("Base de données"),
                                             tr("non ouverte"));
        m_version_schema->setObjectName(QStringLiteral("version_schema"));

        m_chemin_base = new QLabel(m_carte_propos);
        m_chemin_base->setObjectName(QStringLiteral("chemin_base"));
        m_chemin_base->setWordWrap(true);
        m_chemin_base->setTextInteractionFlags(Qt::TextSelectableByMouse);
        Theme::appliquer_variante(m_chemin_base, QStringLiteral("etiquetteSecondaire"));
        colonne->addWidget(m_chemin_base);

        m_grille->addWidget(m_carte_propos, 2, 1);
    }

    // ---------------------------------------------------------------------
    // 8. La Zone sensible : seule carte rouge de la page, seule carte en pleine largeur.
    // ---------------------------------------------------------------------
    {
        QVBoxLayout *colonne = nullptr;
        m_carte_sensible = creer_carte(
            tr("Zone sensible"), QString(), &colonne);
        // Le titre et la bordure rouges : c'est la seule surface du produit qui en porte.
        Theme::appliquer_variante(m_carte_sensible, QStringLiteral("carteSensible"));
        if (auto *titre = m_carte_sensible->findChild<QLabel *>(QStringLiteral("titre_carte"))) {
            Theme::appliquer_variante(titre, QStringLiteral("titreSensible"));
        }

        auto *explication = new QLabel(
            tr("Action irréversible : elle efface vos comptes, vos opérations, vos budgets "
               "et vos catégories, puis recrée les catégories par défaut. Vos réglages (jour "
               "de début, apparence) sont conservés. Une sauvegarde est proposée avant "
               "l'effacement ; si elle échoue, rien n'est effacé."),
            m_carte_sensible);
        explication->setWordWrap(true);
        explication->setMaximumWidth(LARGEUR_LECTURE * 2);
        Theme::appliquer_variante(explication, QStringLiteral("etiquetteSecondaire"));
        colonne->addWidget(explication);

        auto *ligne = new QHBoxLayout;
        ligne->setContentsMargins(0, 0, 0, 0);
        ligne->setSpacing(Jetons::Espace::s);
        m_bouton_restaurer = new QPushButton(tr("Restaurer une sauvegarde…"), m_carte_sensible);
        m_bouton_restaurer->setObjectName(QStringLiteral("bouton_restaurer_sauvegarde"));
        Composants::habiller_bouton(m_bouton_restaurer, Composants::Variante::Danger,
                                    Icones::Nom::Ouvrir);
        connect(m_bouton_restaurer, &QPushButton::clicked, this,
                &PageReglages::restauration_demande);
        ligne->addWidget(m_bouton_restaurer);
        ligne->addWidget(m_ui->bouton_reinitialiser);
        ligne->addStretch(1);
        colonne->addLayout(ligne);

        m_grille->addWidget(m_carte_sensible, 3, 0, 1, 2);
    }

    // Le ressort terminal de chaque carte est posé MAINTENANT, une fois leur contenu en
    // place. Posé dans creer_carte(), il se retrouvait au milieu des widgets (le contenu de
    // la carte étant ajouté après) et le vide s'ouvrait entre le titre et le texte — mesure
    // de la première capture : 150 px de trou dans la carte « Données et sauvegardes ».
    for (QWidget *carte : {m_carte_apparence, m_carte_periode, m_carte_donnees, m_carte_propos,
                           m_carte_sensible}) {
        if (auto *pile = qobject_cast<QVBoxLayout *>(carte->layout())) {
            pile->addStretch(1);
        }
    }

    // Et le ressort de la grille : quand la fenêtre est haute, le vide tombe sous la dernière
    // carte au lieu de se répartir entre les rangées.
    m_grille->setRowStretch(4, 1);

    // ---------------------------------------------------------------------
    // 9. Le câblage.
    // ---------------------------------------------------------------------
    // La borne haute est celle du service, pas un 28 recopié : une seule vérité (RT-15).
    m_ui->compteur_jour->setRange(ServiceParametres::JOUR_DEBUT_MIN,
                                  ServiceParametres::JOUR_DEBUT_MAX);

    Composants::habiller_bouton(m_ui->bouton_enregistrer, Composants::Variante::Principal,
                                Icones::Nom::Succes);
    Composants::habiller_bouton(m_ui->bouton_sauvegarder, Composants::Variante::Secondaire,
                                Icones::Nom::Succes);
    Composants::habiller_bouton(m_ui->bouton_reinitialiser, Composants::Variante::Danger,
                                Icones::Nom::Supprimer);

    // Le titre des cartes réutilise la variante du produit.
    Theme::appliquer_variante(m_ui->etiquette_jour, QStringLiteral("textePrincipal"));
    Theme::appliquer_variante(m_ui->etiquette_du_mois, QStringLiteral("textePrincipal"));
    Theme::appliquer_variante(m_ui->etiquette_explication, QStringLiteral("etiquetteSecondaire"));
    Theme::appliquer_variante(m_ui->etiquette_apercu, QStringLiteral("etiquetteSecondaire"));
    Theme::appliquer_variante(m_ui->etiquette_etat, QStringLiteral("etiquetteSecondaire"));
    Theme::appliquer_variante(m_ui->etiquette_note, QStringLiteral("etiquetteSecondaire"));
    for (QLabel *paragraphe : {m_ui->etiquette_explication, m_ui->etiquette_note,
                               m_ui->etiquette_apercu}) {
        paragraphe->setMaximumWidth(LARGEUR_LECTURE);
    }

    m_ui->compteur_jour->installEventFilter(this);

    connect(m_ui->compteur_jour, QOverload<int>::of(&QSpinBox::valueChanged), this,
            &PageReglages::previsualiser);
    connect(m_ui->bouton_enregistrer, &QPushButton::clicked, this, &PageReglages::enregistrer);
    connect(m_ui->bouton_sauvegarder, &QPushButton::clicked, this,
            &PageReglages::sauvegarder_base);
    connect(m_ui->bouton_reinitialiser, &QPushButton::clicked, this,
            &PageReglages::reinitialiser_donnees);
    connect(m_service_donnees, &ServiceDonnees::donnees_reinitialisees, this,
            &PageReglages::recharger);
    connect(m_service_donnees, &ServiceDonnees::donnees_reinitialisees, this,
            &PageReglages::actualiser_resume);

    // RT-17 : l'abonnement est posé UNE fois. Si le réglage change ailleurs (le dialogue de
    // la page des budgets, ou le thème via l'interrupteur de l'en-tête), cette page se
    // remet à jour toute seule.
    connect(m_service_parametres, &ServiceParametres::parametres_modifies, this,
            &PageReglages::recharger);
    connect(m_service_parametres, &ServiceParametres::parametres_modifies, this,
            &PageReglages::rafraichir_apparence);

    // Les quatre libelles de section du .ui sont remplacés par les titres et sous-titres des
    // cartes. Ils restent dans la page (le .ui ne se modifie pas) mais ne s'affichent plus :
    // un QLabel sans disposition se peindrait a une position quelconque, par-dessus les
    // cartes.
    for (QLabel *remplace : {m_ui->etiquette_section_periode, m_ui->etiquette_explication,
                             m_ui->etiquette_section_donnees,
                             m_ui->etiquette_explication_donnees}) {
        remplace->setVisible(false);
    }

    recharger();
    rafraichir_apparence();
    actualiser_resume();

    // Le premier passage en revue des colonnes ne peut pas se faire dans le constructeur :
    // la page n'a pas encore sa largeur. Il est donc différé d'un tour de boucle, comme le
    // redessin des graphiques du sprint 04 (les enfants sont dimensionnés APRÈS le parent).
    QTimer::singleShot(0, this, &PageReglages::ajuster_colonnes);
}

PageReglages::~PageReglages()
{
    delete m_ui;
}

// ---------------------------------------------------------------------------
// Construction des cartes
// ---------------------------------------------------------------------------
QWidget *PageReglages::creer_carte(const QString &titre, const QString &sous_titre,
                                   QVBoxLayout **contenu)
{
    QFrame *carte = Composants::carte(m_contenu);
    carte->setObjectName(QStringLiteral("carte"));

    auto *pile = new QVBoxLayout(carte);
    pile->setContentsMargins(Jetons::Espace::l, Jetons::Espace::l, Jetons::Espace::l,
                             Jetons::Espace::l);
    pile->setSpacing(Jetons::Espace::s);

    auto *etiquette_titre = new QLabel(titre, carte);
    etiquette_titre->setObjectName(QStringLiteral("titre_carte"));
    Theme::appliquer_variante(etiquette_titre, QStringLiteral("titreSection"));
    pile->addWidget(etiquette_titre);

    if (!sous_titre.isEmpty()) {
        auto *etiquette = new QLabel(sous_titre, carte);
        etiquette->setObjectName(QStringLiteral("sous_titre_carte"));
        etiquette->setWordWrap(true);
        etiquette->setMaximumWidth(LARGEUR_LECTURE);
        Theme::appliquer_variante(etiquette, QStringLiteral("etiquetteSecondaire"));
        pile->addWidget(etiquette);
    }

    // La colonne que l'appelant remplit : c'est la disposition de la carte elle-même, sans
    // conteneur intermédiaire (un QWidget de plus ne servait qu'à compliquer le chemin).
    //
    // La carte contient des étiquettes à repli : elle doit annoncer la même capacité, sinon
    // la grille lui donne la hauteur d'un sizeHint calculé pour une autre largeur.
    QSizePolicy politique = carte->sizePolicy();
    politique.setHeightForWidth(true);
    carte->setSizePolicy(politique);

    *contenu = pile;
    return carte;
}

QLabel *PageReglages::ligne_information(QVBoxLayout *contenu, const QString &libelle,
                                        const QString &valeur)
{
    auto *ligne = new QHBoxLayout;
    ligne->setContentsMargins(0, 0, 0, 0);
    ligne->setSpacing(Jetons::Espace::s);

    QWidget *parent = contenu->parentWidget();
    auto *etiquette_libelle = new QLabel(libelle, parent);
    Theme::appliquer_variante(etiquette_libelle, QStringLiteral("etiquetteSecondaire"));
    // Une largeur minimale commune : les valeurs s'alignent, et deux lignes se lisent comme
    // un tableau, pas comme deux phrases.
    etiquette_libelle->setMinimumWidth(110);
    ligne->addWidget(etiquette_libelle);

    auto *etiquette_valeur = new QLabel(valeur, parent);
    Theme::appliquer_variante(etiquette_valeur, QStringLiteral("textePrincipal"));
    ligne->addWidget(etiquette_valeur, 1);

    contenu->addLayout(ligne);
    return etiquette_valeur;
}

// ---------------------------------------------------------------------------
// Colonnes
// ---------------------------------------------------------------------------
void PageReglages::resizeEvent(QResizeEvent *evenement)
{
    QWidget::resizeEvent(evenement);
    // La largeur des enfants n'est pas encore celle d'après : on repasse une fois la mise
    // en page faite (leçon mesurée du sprint 04, `QTimer::singleShot(0, ...)`).
    QTimer::singleShot(0, this, &PageReglages::ajuster_colonnes);
}

void PageReglages::showEvent(QShowEvent *evenement)
{
    QWidget::showEvent(evenement);
    // Pourquoi ce passage forcé : la première revue de colonnes se fait pendant la
    // construction, quand la page n'a pas encore sa largeur ET quand elle n'est pas encore
    // visible. Or setVisible(false) sur un enfant dont la page est cachée n'est pas
    // enregistré comme « caché volontairement » par Qt : les explications masquées en mode
    // compact réapparaissaient à l'affichage (mesure du 1100 x 720). On refait donc la
    // disposition une fois la page réellement montrée.
    m_disposition_posee = false;
    QTimer::singleShot(0, this, &PageReglages::ajuster_colonnes);
}

void PageReglages::ajuster_colonnes()
{
    if (m_grille == nullptr) {
        return;
    }
    const int colonnes = width() >= SEUIL_DEUX_COLONNES ? 2 : 3;
    if (m_disposition_posee && colonnes == m_colonnes) {
        // Même disposition : on ne défait rien (sinon chaque redimensionnement
        // reconstruirait la grille et ferait clignoter la page).
        return;
    }
    m_colonnes = colonnes;
    m_disposition_posee = true;
    const bool compact = colonnes == 3;

    // Toutes les cartes quittent la grille, puis y rentrent dans le bon ordre : une seule
    // disposition à la fois, aucun widget orphelin.
    for (QWidget *carte : {m_carte_apparence, m_carte_periode, m_carte_donnees, m_carte_propos,
                           m_carte_sensible}) {
        m_grille->removeWidget(carte);
    }

    if (!compact) {
        // Apparence prend toute la largeur : c'est la carte qui porte les trois choix, et
        // à 690 px de large chacun n'a que 210 px pour sa vignette et son texte — mesuré,
        // les explications y passaient à trois lignes et la carte débordait de sa case.
        // Les quatre autres cartes se partagent deux rangées de deux.
        m_grille->addWidget(m_message, 0, 0, 1, 2);
        m_grille->addWidget(m_carte_apparence, 1, 0, 1, 2);
        m_grille->addWidget(m_carte_periode, 2, 0);
        m_grille->addWidget(m_carte_donnees, 2, 1);
        m_grille->addWidget(m_carte_propos, 3, 0);
        m_grille->addWidget(m_carte_sensible, 3, 1);
        m_grille->setColumnStretch(0, 1);
        m_grille->setColumnStretch(1, 1);
        m_grille->setColumnStretch(2, 0);
        m_grille->setRowStretch(4, 0);
        m_grille->setRowStretch(5, 1);
    } else {
        // Trois colonnes compactes : Apparence tient la première sur toute la hauteur,
        // Période et Données se partagent la deuxième, À propos et la zone sensible la
        // troisième. Les explications des cartes se taisent : à 960 px de large, le titre
        // et les contrôles disent déjà l'essentiel, et c'est la hauteur qui manque.
        m_grille->addWidget(m_message, 0, 0, 1, 3);
        m_grille->addWidget(m_carte_apparence, 1, 0, 2, 1);
        m_grille->addWidget(m_carte_periode, 1, 1);
        m_grille->addWidget(m_carte_donnees, 2, 1);
        m_grille->addWidget(m_carte_propos, 1, 2);
        m_grille->addWidget(m_carte_sensible, 2, 2);
        for (int colonne = 0; colonne < 3; ++colonne) {
            m_grille->setColumnStretch(colonne, 1);
        }
        m_grille->setRowStretch(2, 0);
        m_grille->setRowStretch(3, 1);
    }

    // Les trois choix d'apparence : en ligne quand la carte est large, empilés sinon.
    if (m_rangee_choix != nullptr) {
        for (ChoixTheme *choix : {m_choix_systeme, m_choix_clair, m_choix_sombre}) {
            m_rangee_choix->removeWidget(choix);
        }
        // Les anciennes colonnes gardent leur ressort : on remet tout à zéro avant de
        // replacer, sinon la colonne 0 conserve un ressort de 1 et la carte se comprime
        // (mesure : 116 px de large pour une vignette de 84).
        for (int colonne = 0; colonne < 3; ++colonne) {
            m_rangee_choix->setColumnStretch(colonne, 0);
            m_rangee_choix->setRowStretch(colonne, 0);
            m_rangee_choix->setColumnMinimumWidth(colonne, 0);
        }
        int rang = 0;
        for (ChoixTheme *choix : {m_choix_systeme, m_choix_clair, m_choix_sombre}) {
            m_rangee_choix->addWidget(choix, compact ? rang : 0, compact ? 0 : rang);
            m_rangee_choix->setColumnStretch(compact ? 0 : rang, 1);
            ++rang;
        }
    }

    // Les deux rangées de boutons : côte à côte en fenêtre large, l'une sous l'autre en
    // colonne étroite (« Sauvegarder la base » et « Exporter les opérations » demandaient
    // 370 px et se rognaient à 260 — vu sur la capture du 960 x 600).
    if (m_ligne_periode != nullptr) {
        m_ligne_periode->removeWidget(m_ui->bouton_enregistrer);
        m_ligne_periode->addWidget(m_ui->bouton_enregistrer, compact ? 1 : 0, compact ? 0 : 4);
        m_ligne_periode->setColumnStretch(3, compact ? 0 : 1);
    }
    // En colonne étroite, les phrases longues cèdent la place aux contrôles : c'est la
    // hauteur qui manque (164 px par carte). L'aperçu de période, la note d'export et le
    // résumé de la base se taisent — les trois sont visibles dès que la fenêtre s'élargit,
    // et aucun ne porte une action.
    for (QLabel *paragraphe : {m_ui->etiquette_apercu, m_ui->etiquette_note, m_resume_base}) {
        if (paragraphe != nullptr) {
            paragraphe->setVisible(!compact);
        }
    }

    if (m_ligne_donnees != nullptr) {
        m_ligne_donnees->removeWidget(m_bouton_exporter);
        m_ligne_donnees->removeWidget(m_bouton_importer);
        m_ligne_donnees->addWidget(m_bouton_exporter, compact ? 1 : 0, compact ? 0 : 1);
        m_ligne_donnees->addWidget(m_bouton_importer, compact ? 2 : 1, 0);
        m_ligne_donnees->setColumnStretch(1, 0);
        m_ligne_donnees->setColumnStretch(2, compact ? 0 : 1);
    }

    // Les choix d'apparence passent en version réduite (titre + marque de sélection) :
    // à 116 px de large, une vignette de 84 px et son explication ne cohabitent pas.
    for (ChoixTheme *choix : {m_choix_systeme, m_choix_clair, m_choix_sombre}) {
        choix->definir_compact(compact);
    }

    // Les explications sous les titres de carte se taisent en mode compact.
    for (QWidget *carte : {m_carte_apparence, m_carte_periode, m_carte_donnees, m_carte_propos,
                           m_carte_sensible}) {
        if (auto *explication = carte == nullptr ? nullptr
                                                 : carte->findChild<QLabel *>(
                                                       QStringLiteral("sous_titre_carte"))) {
            explication->setVisible(!compact);
        }
    }
    m_grille->invalidate();
    // Les cartes viennent de changer de contenu (explications, notes, boutons) : on force
    // le calcul tout de suite, sinon une capture prise dans la foulée montre l'ancienne
    // géométrie.
    m_grille->activate();
}

// ---------------------------------------------------------------------------
// Apparence
// ---------------------------------------------------------------------------
void PageReglages::set_etat_systeme(bool detecte, bool sombre)
{
    m_systeme_detecte = detecte;
    m_systeme_sombre = sombre;
    rafraichir_apparence();
}

void PageReglages::choisir_apparence()
{
    auto *choix = qobject_cast<ChoixTheme *>(sender());
    if (choix == nullptr) {
        return;
    }
    // La page DIT ce que l'utilisateur veut ; la fenêtre applique et enregistre, puis
    // rappelle rafraichir_apparence() par parametres_modifies. Un seul chemin de décision.
    emit apparence_choisie(choix->apparence());
}

void PageReglages::rafraichir_apparence()
{
    if (m_choix_systeme == nullptr || m_service_parametres == nullptr) {
        return;
    }

    const ServiceParametres::PreferenceTheme preference = m_service_parametres->preference_theme();

    m_choix_systeme->set_actif(preference == ServiceParametres::PreferenceTheme::Systeme);
    m_choix_clair->set_actif(preference == ServiceParametres::PreferenceTheme::Clair);
    m_choix_sombre->set_actif(preference == ServiceParametres::PreferenceTheme::Sombre);

    // Ce que la carte « Système » a le droit de promettre, et rien de plus. Une seule ligne :
    // quand la détection est impossible, on le dit À CÔTÉ de la carte et non dedans (la carte
    // grandissait de deux lignes, et la page ne tenait plus dans 900 px de haut).
    m_choix_systeme->set_note(m_systeme_detecte ? QString()
                                                : tr("Non détectable sur ce système."));

    switch (preference) {
    case ServiceParametres::PreferenceTheme::Systeme:
        if (!m_systeme_detecte) {
            m_etat_apparence->setText(
                tr("Apparence : le logiciel suivrait le système, mais la détection n'est pas "
                   "disponible ici — c'est le mode clair qui s'applique."));
        } else {
            m_etat_apparence->setText(
                m_systeme_sombre
                    ? tr("Apparence : le logiciel suit le système, qui demande actuellement le "
                         "mode sombre.")
                    : tr("Apparence : le logiciel suit le système, qui demande actuellement le "
                         "mode clair."));
        }
        break;
    case ServiceParametres::PreferenceTheme::Sombre:
        m_etat_apparence->setText(tr("Apparence : mode sombre, quel que soit le réglage de "
                                     "Windows."));
        break;
    case ServiceParametres::PreferenceTheme::Clair:
    default:
        m_etat_apparence->setText(tr("Apparence : mode clair, quel que soit le réglage de "
                                     "Windows."));
        break;
    }
}

// ---------------------------------------------------------------------------
// Données
// ---------------------------------------------------------------------------
void PageReglages::set_informations_base(const QString &chemin, int version_schema)
{
    m_chemin_base_texte = chemin;
    m_version_schema_valeur = version_schema;

    if (m_version_schema != nullptr) {
        m_version_schema->setText(version_schema > 0
                                      ? tr("schéma v%1").arg(version_schema)
                                      : tr("non ouverte"));
    }
    if (m_chemin_base != nullptr) {
        // Le chemin COMPLET est dans l'infobulle et sélectionnable ; à l'écran, seul le nom
        // du fichier est mis en avant. Un tableau de bord de réglages n'est pas un journal
        // technique (directive §5.E).
        const QString nom = QFileInfo(chemin).fileName();
        m_chemin_base->setText(nom.isEmpty() ? tr("Base non ouverte")
                                             : tr("Fichier : %1").arg(nom));
        m_chemin_base->setToolTip(chemin);
    }
    actualiser_resume();
}

void PageReglages::actualiser_resume()
{
    if (m_resume_base == nullptr || m_service_donnees == nullptr) {
        return;
    }

    const ServiceDonnees::Resume resume = m_service_donnees->resume();

    // Les nombres au pluriel sont écrits en toutes lettres : le produit ne charge aucun
    // fichier .qm, donc « %n compte(s) » s'afficherait avec ses parenthèses.
    const QString comptes = resume.comptes == 1
                                ? tr("1 compte")
                                : tr("%1 comptes").arg(resume.comptes);
    const QString operations = resume.transactions == 1
                                   ? tr("1 opération")
                                   : tr("%1 opérations").arg(resume.transactions);
    const QString budgets = resume.budgets == 1 ? tr("1 budget")
                                                : tr("%1 budgets").arg(resume.budgets);

    m_resume_base->setText(tr("Votre base contient %1, %2 et %3.")
                               .arg(comptes, operations, budgets));
}

void PageReglages::sauvegarder_base()
{
    // Le dialogue système, le nom proposé et le message de fin viennent tous de
    // SauvegardeBase : la page, la fenêtre et le menu Fichier font le MÊME geste.
    SauvegardeBase::sauvegarder_avec_dialogue(m_service_donnees, this);
}

void PageReglages::reinitialiser_donnees()
{
    DialogueReinitialisation dialogue(m_service_donnees, this);

    // La fenêtre peut rester ouverte (sauvegarde impossible) : exec() ne rend la main qu'une
    // fois la question tranchée, et le message ne s'affiche que si des données sont parties.
    if (dialogue.exec() != QDialog::Accepted) {
        return;
    }

    m_message->afficher(tr("Vos données ont été effacées. Les catégories par défaut ont été "
                           "recréées."),
                        MessageAction::Type::Succes);
}

// ---------------------------------------------------------------------------
// Période budgétaire (inchangé dans son comportement)
// ---------------------------------------------------------------------------
void PageReglages::recharger()
{
    m_jour_enregistre = m_service_parametres->jour_debut_mois();

    // Pas de signal pendant la remise en place : sinon previsualiser() repeint un aperçu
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

    // Deux cas se distinguent à l'écran : le premier réglage, et la modification. Le second
    // déplace des plafonds déjà posés, et l'utilisateur doit le savoir avant de cliquer.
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
        // ne touche à rien d'autre.
        m_message->afficher(resultat.message(), MessageAction::Type::Erreur);
        return;
    }

    // parametres_modifies() a déjà remis la page d'aplomb (abonnement ci-dessus) ; on ne
    // réécrit donc pas l'état ici, on se contente de confirmer.
    m_message->afficher(tr("Le mois commence maintenant le %1.").arg(jour_en_toutes_lettres(jour)),
                        MessageAction::Type::Succes);
}

// ---------------------------------------------------------------------------
// Contrat clavier
// ---------------------------------------------------------------------------
void PageReglages::action_principale()
{
    if (m_ui->bouton_enregistrer->isEnabled()) {
        enregistrer();
    }
}

void PageReglages::supprimer_ligne()
{
    // Rien à supprimer ici : le slot existe pour que le contrat soit le même partout.
}

void PageReglages::rafraichir_affichage()
{
    // Les quatre libelles de section du .ui sont remplacés par les titres et sous-titres des
    // cartes. Ils restent dans la page (le .ui ne se modifie pas) mais ne s'affichent plus :
    // un QLabel sans disposition se peindrait a une position quelconque, par-dessus les
    // cartes.
    for (QLabel *remplace : {m_ui->etiquette_section_periode, m_ui->etiquette_explication,
                             m_ui->etiquette_section_donnees,
                             m_ui->etiquette_explication_donnees}) {
        remplace->setVisible(false);
    }

    recharger();
    rafraichir_apparence();
    actualiser_resume();
}

void PageReglages::effacer_filtres()
{
    // Cette page n'a pas de filtre : le geste n'a rien à faire.
}

bool PageReglages::eventFilter(QObject *objet, QEvent *evenement)
{
    // Entrée dans le champ du jour = « Enregistrer », à la même condition que le bouton.
    if (objet == m_ui->compteur_jour && evenement->type() == QEvent::KeyPress) {
        const int touche = static_cast<QKeyEvent *>(evenement)->key();
        if (touche == Qt::Key_Return || touche == Qt::Key_Enter) {
            action_principale();
            return true;
        }
    }
    return QWidget::eventFilter(objet, evenement);
}
