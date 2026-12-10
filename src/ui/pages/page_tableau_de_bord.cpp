// ----------------------------------------------------------------------------
// page_tableau_de_bord.cpp
// Rôle    : implementation de page_tableau_de_bord.h (BO-8, S9b ; refonte sprint 06).
// Module  : BO-8 (tableau de bord) · sprint 06   Auteur : Stane   Date : 10/12/2026
// ----------------------------------------------------------------------------
#include "page_tableau_de_bord.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QLocale>
#include <QProgressBar>
#include <QPushButton>
#include <QResizeEvent>
#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>

#include "core/formatage_montant.h"
#include "core/modele/progression_budget.h"
#include "core/services/service_budget.h"
#include "core/services/service_epargne.h"
#include "core/services/service_recurrence.h"
#include "core/modele/objectif_epargne.h"
#include "ui/composants.h"
#include "ui/pages/page_analyses.h"
#include "ui/graphiques/graphiques.h"
#include "ui/icones.h"
#include "ui/jetons.h"
#include "ui/theme.h"

namespace
{
// Les seuils de la progression d'ensemble. Ils sont ici, une seule fois, et la recette les
// nomme : ce sont les mêmes que la page Budgets pour une ligne (80 % d'alerte), donc l'écran
// d'accueil et la page de détail ne peuvent pas dire deux choses différentes.
const int SEUIL_ALERTE = 80;

// Le seuil du passage des indicateurs de 4 en ligne à 2 x 2. Mesuré : à quatre cartes dans
// 960 px de fenêtre, chaque montant disposait de 210 px et « 1 250 000 FCFA » ne tenait plus
// sur une ligne — il était élingu\u00e9. Deux par deux, il en a 430.
const int SEUIL_QUATRE_EN_LIGNE = 1180;

// « 1 opération » / « 6 opérations » : le produit ne charge aucun fichier .qm, donc
// « %n opération(s) » s'afficherait avec ses parenthèses.
QString en_operations(int nombre)
{
    return nombre == 1 ? QObject::tr("1 opération") : QObject::tr("%1 opérations").arg(nombre);
}

// La variation d'une valeur par rapport à la période précédente, en toutes lettres.
// Rend une chaîne vide quand la comparaison n'a pas de sens : c'est l'appelant qui décide
// de cacher la ligne, jamais de deviner un pourcentage sur zéro.
QString texte_variation(qint64 courant, qint64 precedent)
{
    if (precedent <= 0) {
        return QString();
    }
    const double pourcentage = 100.0 * static_cast<double>(courant - precedent)
                               / static_cast<double>(precedent);
    const int arrondi = static_cast<int>(pourcentage < 0 ? pourcentage - 0.5 : pourcentage + 0.5);
    if (arrondi == 0) {
        return QObject::tr("identique à la période précédente");
    }
    return arrondi > 0 ? QObject::tr("%1 % de plus que la période précédente").arg(arrondi)
                       : QObject::tr("%1 % de moins que la période précédente").arg(-arrondi);
}
} // namespace

PageTableauDeBord::PageTableauDeBord(ServiceBudget *service_budget, QWidget *parent)
    : QWidget(parent)
    , m_service_budget(service_budget)
{
    setObjectName(QStringLiteral("PageTableauDeBord"));
    construire_interface();

    // Le rafraîchissement est piloté par les SIGNAUX des services que la fenêtre branche
    // (elle seule les connaît tous). Ici, on ne pose qu'un point d'entrée public.
    rafraichir();

    // La première revue des colonnes ne peut pas se faire dans le constructeur : la page
    // n'a pas encore sa largeur (leçon du sprint 04).
    QTimer::singleShot(0, this, &PageTableauDeBord::ajuster_rangee);
}

QWidget *PageTableauDeBord::carte_indicateur(const QString &libelle, const QString &nom_objet,
                                             QLabel **valeur, QLabel **precision,
                                             QLabel **variation)
{
    // On ne renomme PAS la carte : la feuille de style du produit vise `QFrame#carte`, et un
    // nom d'objet différent la laissait sans fond ni bordure (mesure du 07/12).
    QFrame *carte = Composants::carte(this);
    carte->setObjectName(QStringLiteral("carte"));

    // Le texte de la précision et de la variation se replie : la carte doit annoncer qu'elle
    // sait calculer sa hauteur pour une largeur donnée, sinon Qt lui donne la hauteur d'un
    // sizeHint calculé pour une autre largeur et les étiquettes se chevauchent (mesure du
    // 10/12 en 960 x 600, après le passage à deux par deux).
    QSizePolicy politique = carte->sizePolicy();
    politique.setHeightForWidth(true);
    carte->setSizePolicy(politique);

    auto *colonne = new QVBoxLayout(carte);
    colonne->setContentsMargins(Jetons::Espace::l, Jetons::Espace::m, Jetons::Espace::l,
                                Jetons::Espace::m);
    colonne->setSpacing(Jetons::Espace::xs);

    QLabel *titre = new QLabel(libelle, carte);
    Theme::appliquer_variante(titre, QStringLiteral("libelleKpi"));
    colonne->addWidget(titre);

    // Le chiffre : le seul que l'oeil doit trouver en un dixième de seconde. Police des
    // montants (chiffres tabulaires) et taille du grand titre du produit.
    QLabel *chiffre = new QLabel(QStringLiteral("—"), carte);
    chiffre->setObjectName(nom_objet);
    QFont police = Composants::police_montants();
    police.setPointSize(Jetons::Typo::titre);
    police.setBold(true);
    chiffre->setFont(police);
    Theme::appliquer_variante(chiffre, QStringLiteral("montantKpi"));
    colonne->addWidget(chiffre);

    QLabel *detail = new QLabel(QString(), carte);
    Theme::appliquer_variante(detail, QStringLiteral("etiquetteSecondaire"));
    detail->setWordWrap(true);
    colonne->addWidget(detail);

    // La variation : une ligne de plus, jamais un badge flottant. Cachée par défaut, et
    // montrée seulement quand rafraichir() a quelque chose d'honnête à dire.
    QLabel *ligne_variation = new QLabel(QString(), carte);
    Theme::appliquer_variante(ligne_variation, QStringLiteral("variationKpi"));
    ligne_variation->setWordWrap(true);
    ligne_variation->setVisible(false);
    colonne->addWidget(ligne_variation);

    colonne->addStretch(1);

    *valeur = chiffre;
    *precision = detail;
    *variation = ligne_variation;
    return carte;
}

QWidget *PageTableauDeBord::bloc(const QString &titre, QWidget *contenu)
{
    QFrame *carte = Composants::carte(this);
    carte->setObjectName(QStringLiteral("carte"));

    auto *colonne = new QVBoxLayout(carte);
    colonne->setContentsMargins(Jetons::Espace::l, Jetons::Espace::m, Jetons::Espace::l,
                                Jetons::Espace::m);
    colonne->setSpacing(Jetons::Espace::xs);

    QLabel *etiquette = new QLabel(titre, carte);
    Theme::appliquer_variante(etiquette, QStringLiteral("titreSection"));
    colonne->addWidget(etiquette);
    colonne->addWidget(contenu);
    colonne->addStretch(1);
    return carte;
}

void PageTableauDeBord::construire_interface()
{
    QVBoxLayout *page = new QVBoxLayout();
    page->setContentsMargins(Jetons::Espace::l, Jetons::Espace::l, Jetons::Espace::l,
                             Jetons::Espace::l);
    page->setSpacing(Jetons::Espace::s);

    // --- Les quatre indicateurs ------------------------------------------------
    m_rangee_kpi = new QWidget(this);
    m_rangee_kpi->setObjectName(QStringLiteral("bloc_indicateurs"));
    m_grille_kpi = new QGridLayout(m_rangee_kpi);
    m_grille_kpi->setContentsMargins(0, 0, 0, 0);
    m_grille_kpi->setHorizontalSpacing(Jetons::Espace::l);
    m_grille_kpi->setVerticalSpacing(Jetons::Espace::l);

    m_carte_revenus = carte_indicateur(tr("Revenus de la période"), QStringLiteral("revenus_valeur"),
                                       &m_revenus, &m_precision_revenus, &m_variation_revenus);
    m_carte_depenses = carte_indicateur(tr("Dépenses de la période"),
                                        QStringLiteral("depenses_valeur"), &m_depenses,
                                        &m_precision_depenses, &m_variation_depenses);
    m_carte_flux = carte_indicateur(tr("Flux net"), QStringLiteral("flux_net_valeur"), &m_flux_net,
                                    &m_precision_flux, &m_variation_flux);
    // La carte du budget n'a pas de ligne de variation (on ne compare pas un reste a un
    // reste d'une autre periode) : elle recoit un pointeur jetable, et surtout PAS celui des
    // revenus, qu'elle ecraserait.
    QLabel *variation_sans_objet = nullptr;
    m_carte_budget = carte_indicateur(tr("Budget restant"), QStringLiteral("budget_valeur"),
                                      &m_budget_restant, &m_precision_budget,
                                      &variation_sans_objet);

    // La barre de progression va DANS la carte du budget : « reste à dépenser » sans le
    // plafond consommé ne dit pas où l'on en est, et une carte « Progression d'ensemble »
    // séparée redisait la même chose avec les mêmes nombres.
    auto *colonne_budget = qobject_cast<QVBoxLayout *>(m_carte_budget->layout());
    m_progression = new QProgressBar(m_carte_budget);
    m_progression->setObjectName(QStringLiteral("progression_globale"));
    m_progression->setRange(0, 100);
    m_progression->setValue(0);
    m_progression->setTextVisible(false);
    m_progression->setFixedHeight(8);
    if (colonne_budget != nullptr) {
        colonne_budget->insertWidget(2, m_progression);
    }

    m_grille_kpi->addWidget(m_carte_revenus, 0, 0);
    m_grille_kpi->addWidget(m_carte_depenses, 0, 1);
    m_grille_kpi->addWidget(m_carte_flux, 0, 2);
    m_grille_kpi->addWidget(m_carte_budget, 0, 3);
    page->addWidget(m_rangee_kpi);

    // S13 : un résumé d'objectif visible sur l'accueil, alimenté exclusivement par les
    // versements déclarés (aucune lecture de solde ni de transaction).
    m_ligne_epargne = new QLabel(this);
    m_ligne_epargne->setObjectName(QStringLiteral("resume_objectif_epargne"));
    m_ligne_epargne->setWordWrap(true);
    Theme::appliquer_variante(m_ligne_epargne, QStringLiteral("etiquetteSecondaire"));
    page->addWidget(m_ligne_epargne);
    m_ligne_recurrences = new QLabel(this);
    m_ligne_recurrences->setObjectName(QStringLiteral("resume_echeances_recurrence"));
    m_ligne_recurrences->setWordWrap(true);
    Theme::appliquer_variante(m_ligne_recurrences, QStringLiteral("etiquetteSecondaire"));
    page->addWidget(m_ligne_recurrences);

    // --- L'état vide -----------------------------------------------------------
    // « Aucun compte » n'est pas une erreur : c'est le premier jour. La carte « Pour
    // commencer » n'est pas une carte au sens du produit — c'est un écran d'accueil, centré
    // verticalement, qui occupe la place des indicateurs. Mesure de la première version :
    // encadrée comme une carte ordinaire, elle laissait 500 px de cadre vide sous son texte,
    // ce qui ressemblait à un bug plutôt qu'à un début.
    m_bloc_vide = new QWidget(this);
    m_bloc_vide->setObjectName(QStringLiteral("bloc_sans_donnees"));
    auto *colonne_vide = new QVBoxLayout(m_bloc_vide);
    colonne_vide->setContentsMargins(Jetons::Espace::xl, Jetons::Espace::xl,
                                     Jetons::Espace::xl, Jetons::Espace::xl);
    colonne_vide->setSpacing(Jetons::Espace::s);
    colonne_vide->addStretch(1);

    auto *titre_vide = new QLabel(tr("Votre tableau de bord attend ses premières opérations"),
                                  m_bloc_vide);
    Theme::appliquer_variante(titre_vide, QStringLiteral("titreSection"));
    titre_vide->setAlignment(Qt::AlignHCenter);
    colonne_vide->addWidget(titre_vide);

    auto *texte_vide = new QLabel(
        tr("Aucun compte n'est encore ouvert : il n'y a donc rien à additionner, et ce n'est "
           "pas une erreur. Créez un compte, puis enregistrez une opération — les revenus, "
           "les dépenses et le flux net de la période apparaîtront ici, calculés à partir de "
           "vos vrais chiffres."),
        m_bloc_vide);
    texte_vide->setWordWrap(true);
    texte_vide->setAlignment(Qt::AlignHCenter);
    texte_vide->setMaximumWidth(560);
    Theme::appliquer_variante(texte_vide, QStringLiteral("etiquetteSecondaire"));
    // Deux ressorts plutôt que `addWidget(..., AlignHCenter)` : avec un alignement seul, la
    // disposition ne demandait pas la hauteur du repli et la dernière ligne du paragraphe
    // n'était pas peinte (mesure du 1440 x 900 sur base vide : « … les revenus, les »).
    auto *ligne_texte_vide = new QHBoxLayout;
    ligne_texte_vide->setContentsMargins(0, 0, 0, 0);
    ligne_texte_vide->addStretch(1);
    ligne_texte_vide->addWidget(texte_vide);
    ligne_texte_vide->addStretch(1);
    colonne_vide->addLayout(ligne_texte_vide);

    auto *ligne_vide = new QHBoxLayout;
    ligne_vide->setContentsMargins(0, 0, 0, 0);
    ligne_vide->setSpacing(Jetons::Espace::s);
    ligne_vide->addStretch(1);
    m_bouton_commencer = new QPushButton(tr("Créer un compte"), m_bloc_vide);
    m_bouton_commencer->setObjectName(QStringLiteral("bouton_creer_compte"));
    Composants::habiller_bouton(m_bouton_commencer, Composants::Variante::Principal,
                                Icones::Nom::Ajouter);
    connect(m_bouton_commencer, &QPushButton::clicked, this, &PageTableauDeBord::aller_aux_comptes);
    ligne_vide->addWidget(m_bouton_commencer);
    ligne_vide->addStretch(1);
    colonne_vide->addLayout(ligne_vide);

    colonne_vide->addStretch(1);
    page->addWidget(m_bloc_vide, 1);
    m_bloc_vide->setVisible(false);

    // --- Les alertes ------------------------------------------------------------
    QWidget *contenu_alertes = new QWidget(this);
    auto *colonne_alertes = new QVBoxLayout(contenu_alertes);
    colonne_alertes->setContentsMargins(0, 0, 0, 0);
    colonne_alertes->setSpacing(Jetons::Espace::xs);

    m_texte_alertes = new QLabel(contenu_alertes);
    Theme::appliquer_variante(m_texte_alertes, QStringLiteral("etiquetteSecondaire"));
    m_texte_alertes->setWordWrap(true);
    colonne_alertes->addWidget(m_texte_alertes);

    m_alertes = new QListWidget(contenu_alertes);
    m_alertes->setObjectName(QStringLiteral("liste_alertes"));
    m_alertes->setSelectionMode(QAbstractItemView::NoSelection);
    m_alertes->setFocusPolicy(Qt::NoFocus);
    m_alertes->setFrameShape(QFrame::NoFrame);
    // Cinq lignes de haut : au-delà, la liste défile. Sans cette borne, la taille suggérée
    // d'un QListWidget (256 px) imposait sa hauteur à toute la carte même avec deux lignes
    // dedans — mesure du 10/12, deux cartes vides de 240 px de haut.
    m_alertes->setMaximumHeight(140);
    // Sprint 04 : ni maximum ni minimum. La hauteur vient de l'étirement du bloc, qui la
    // fait grandir à 1440 x 900 et la laisse se réduire dans la petite fenêtre sans rien
    // couper. Un QListWidget sait déjà défiler quand il manque de place.
    colonne_alertes->addWidget(m_alertes);

    m_bloc_alerte = bloc(tr("Alertes de dépassement"), contenu_alertes);

    // --- Le suivi budget par budget --------------------------------------------
    // Il ne s'agit pas d'un second tableau de bord : c'est la MÊME donnée que la page
    // Budgets (progressions()), présentée là où l'utilisateur regarde ses chiffres, avec le
    // nom, le consommé, le plafond et le pourcentage. Aucune requête nouvelle, aucun calcul
    // nouveau : c'est le modèle ProgressionBudget qui parle.
    QWidget *contenu_budgets = new QWidget(this);
    auto *colonne_budgets = new QVBoxLayout(contenu_budgets);
    colonne_budgets->setContentsMargins(0, 0, 0, 0);
    colonne_budgets->setSpacing(Jetons::Espace::xs);

    m_suivi_budgets = new QListWidget(contenu_budgets);
    m_suivi_budgets->setObjectName(QStringLiteral("liste_suivi_budgets"));
    m_suivi_budgets->setSelectionMode(QAbstractItemView::NoSelection);
    m_suivi_budgets->setFocusPolicy(Qt::NoFocus);
    m_suivi_budgets->setFrameShape(QFrame::NoFrame);
    m_suivi_budgets->setMaximumHeight(140);
    colonne_budgets->addWidget(m_suivi_budgets);

    m_bloc_budgets = bloc(tr("Suivi des budgets"), contenu_budgets);

    // Les deux blocs côte à côte : la moitié basse de l'onglet sert enfin à deux choses.
    auto *rangee_blocs = new QHBoxLayout;
    rangee_blocs->setContentsMargins(0, 0, 0, 0);
    rangee_blocs->setSpacing(Jetons::Espace::l);
    // Les deux blocs ont une HAUTEUR BORNÉE, et le vide restant tombe sur le fond de la page
    // plutôt que dans deux cadres de 500 px. Mesure du 10/12 à 1440 x 900 : deux cartes
    // étirées à la hauteur du vide ressemblaient à deux panneaux inachevés ; la même page
    // avec deux cartes bornées et du fond dessous se lit comme un tableau de bord qui a de la
    // place. Les listes, elles, défilent quand elles grandissent : rien n'est perdu.
    for (QWidget *bloc_liste : {m_bloc_alerte, m_bloc_budgets}) {
        bloc_liste->setMaximumHeight(200);
        bloc_liste->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
    }
    rangee_blocs->addWidget(m_bloc_alerte, 1);
    rangee_blocs->addWidget(m_bloc_budgets, 1);
    page->addLayout(rangee_blocs);
    page->addStretch(1);

    // --- BO-1 (S11a) : les graphiques, sous garde --------------------------------
    QWidget *contenu_chiffres = new QWidget(this);
    contenu_chiffres->setObjectName(QStringLiteral("contenu_chiffres"));
    contenu_chiffres->setLayout(page);


    QVBoxLayout *racine = new QVBoxLayout(this);
    racine->setContentsMargins(0, 0, 0, 0);
    racine->setSpacing(Jetons::Espace::s);

    QWidget *vue_graphiques = Graphiques::creer_vue(m_service_budget, this);
    m_vue_graphiques = vue_graphiques;
    if (vue_graphiques != nullptr) {
        QTabWidget *onglets = new QTabWidget(this);
        onglets->setObjectName(QStringLiteral("onglets_tableau_de_bord"));
        onglets->addTab(contenu_chiffres, tr("Chiffres"));
        onglets->addTab(vue_graphiques, tr("Graphiques"));
        // Sprint 04 (cause n° 2) : facteur d'étirement EXPLICITE sur la zone principale.
        racine->addWidget(onglets, 1);
    } else {
        m_texte_sans_graphiques = new QLabel(Graphiques::message_indisponible(), this);
        m_texte_sans_graphiques->setObjectName(QStringLiteral("texte_sans_graphiques"));
        Theme::appliquer_variante(m_texte_sans_graphiques,
                                   QStringLiteral("etiquetteSecondaire"));
        m_texte_sans_graphiques->setWordWrap(true);
        page->insertWidget(page->count() - 1, m_texte_sans_graphiques);
        racine->addWidget(contenu_chiffres);
    }
}

void PageTableauDeBord::installer_epargne(ServiceEpargne *epargne)
{
    if (m_service_epargne != nullptr) {
        disconnect(m_service_epargne, nullptr, this, nullptr);
    }
    m_service_epargne = epargne;
    if (m_service_epargne != nullptr) {
        connect(m_service_epargne, &ServiceEpargne::objectifs_modifies, this,
                &PageTableauDeBord::rafraichir_objectif_epargne);
    }
    rafraichir_objectif_epargne();
}

void PageTableauDeBord::installer_recurrences(ServiceRecurrence *recurrences)
{
    if (m_service_recurrence != nullptr) disconnect(m_service_recurrence, nullptr, this, nullptr);
    m_service_recurrence = recurrences;
    if (m_service_recurrence != nullptr)
        connect(m_service_recurrence, &ServiceRecurrence::recurrences_modifiees,
                this, &PageTableauDeBord::rafraichir);
    rafraichir();
}

void PageTableauDeBord::rafraichir_objectif_epargne()
{
    if (m_ligne_epargne == nullptr) return;
    if (m_service_epargne == nullptr) {
        m_ligne_epargne->hide();
        return;
    }
    const QList<ObjectifEpargne> objectifs = m_service_epargne->lister();
    for (const ObjectifEpargne &objectif : objectifs) {
        if (objectif.cloture || objectif.est_atteint()) continue;
        m_ligne_epargne->setText(tr("Objectif d’épargne : %1 — %2 sur %3 (%4 %%)")
            .arg(objectif.nom, formater_montant(objectif.montant_epargne_cents),
                 formater_montant(objectif.montant_cible_cents))
            .arg(objectif.progression_pourcent()));
        m_ligne_epargne->show();
        return;
    }
    m_ligne_epargne->hide();
}

void PageTableauDeBord::resizeEvent(QResizeEvent *evenement)
{
    QWidget::resizeEvent(evenement);
    // La largeur des enfants n'est pas encore celle d'après : on repasse une fois la mise en
    // page faite (leçon mesurée du sprint 04, `QTimer::singleShot(0, ...)`).
    QTimer::singleShot(0, this, &PageTableauDeBord::ajuster_rangee);
}

void PageTableauDeBord::ajuster_rangee()
{
    if (m_grille_kpi == nullptr) {
        return;
    }
    const bool quatre = width() >= SEUIL_QUATRE_EN_LIGNE;

    // Le suivi budget par budget n'apparait qu'en fenetre large. Mesure du 10/12 : à
    // 960 x 600 il reste 341 px pour toute la page ; les quatre indicateurs en deux par deux
    // en prennent 232 et le bloc des alertes 90 — le second bloc n'y tenait pas, et une page
    // qui deborde rogne son contenu. La liste complete reste sur la page Budgets, à un clic
    // du dock : rien n'est perdu.
    // Sur une base vide, les deux blocs du bas n'ont rien a dire : le bloc d'accueil suffit.
    const bool vide = m_bloc_vide != nullptr && m_bloc_vide->isVisible();
    if (m_bloc_budgets != nullptr) {
        m_bloc_budgets->setVisible(quatre && !vide);
    }
    if (m_bloc_alerte != nullptr && vide) {
        m_bloc_alerte->setVisible(false);
    }
    // Le DETAIL des alertes n'apparait qu'en fenetre large. À 960 x 600 il reste 310 px sous
    // les onglets : les quatre indicateurs en deux par deux en prennent 212, la liste des
    // alertes n'y tient pas. Le bloc garde donc sa phrase de synthese (« 2 budgets à
    // surveiller »), la liste detaillee reste sur la page Budgets, à un clic du dock.
    if (m_bloc_alerte != nullptr) {
        m_bloc_alerte->setMaximumHeight(quatre ? 200 : 88);
    }
    m_rangee_compacte = !quatre;
    if (m_alertes != nullptr) {
        m_alertes->setVisible(quatre && m_alertes->count() > 0);
    }
    if (m_rangee_posee && quatre == !m_deux_par_deux) {
        return;
    }
    m_deux_par_deux = !quatre;
    m_rangee_posee = true;

    for (QWidget *carte : {m_carte_revenus, m_carte_depenses, m_carte_flux, m_carte_budget}) {
        m_grille_kpi->removeWidget(carte);
    }

    if (quatre) {
        m_grille_kpi->addWidget(m_carte_revenus, 0, 0);
        m_grille_kpi->addWidget(m_carte_depenses, 0, 1);
        m_grille_kpi->addWidget(m_carte_flux, 0, 2);
        m_grille_kpi->addWidget(m_carte_budget, 0, 3);
        for (int colonne = 0; colonne < 4; ++colonne) {
            m_grille_kpi->setColumnStretch(colonne, 1);
        }
    } else {
        m_grille_kpi->addWidget(m_carte_revenus, 0, 0);
        m_grille_kpi->addWidget(m_carte_depenses, 0, 1);
        m_grille_kpi->addWidget(m_carte_flux, 1, 0);
        m_grille_kpi->addWidget(m_carte_budget, 1, 1);
        m_grille_kpi->setColumnStretch(0, 1);
        m_grille_kpi->setColumnStretch(1, 1);
    }

    // Invalid et surtout updateGeometry : `invalidate()` recalcule la grille, mais la
    // HAUTEUR de la rangee reste celle de l'ancienne disposition tant que le parent n'est pas
    // reinterroge. Mesure du 10/12 : sans ces trois lignes, le passage a deux par deux
    // ecrasait les quatre cartes dans 150 px et leurs etiquettes se chevauchaient.
    m_grille_kpi->invalidate();
    m_rangee_kpi->updateGeometry();
    if (QWidget *parent = m_rangee_kpi->parentWidget()) {
        if (QLayout *disposition = parent->layout()) {
            disposition->invalidate();
        }
    }
}

void PageTableauDeBord::rafraichir()
{
    // Les graphiques suivent la page : ils sont relus au même moment qu'elle, donc un
    // tableau de bord qui vient de voir une dépense ne montre jamais un camembert de la
    // veille. Sans le module, cet appel ne fait rien (Graphiques::rafraichir).
    Graphiques::rafraichir(m_vue_graphiques);
    rafraichir_objectif_epargne();
    if (m_ligne_recurrences != nullptr && m_service_recurrence != nullptr) {
        const int n = m_service_recurrence->compter_dans_les_jours(QDate::currentDate(), 7);
        m_ligne_recurrences->setText(tr("%1 échéance(s) dans les 7 prochains jours").arg(n));
        m_ligne_recurrences->show();
    }

    // Une page sans service (fenêtre construite sans base) affiche des tirets, jamais un
    // plantage.
    if (m_service_budget == nullptr) {
        return;
    }

    const QDate aujourdhui = QDate::currentDate();
    const ServiceBudget::TotauxPeriode totaux = m_service_budget->totaux_periode(aujourdhui);
    const ServiceBudget::TotauxPeriode precedents =
        m_service_budget->totaux_periode_precedente(aujourdhui);
    const QList<ProgressionBudget> suivis = m_service_budget->progressions(aujourdhui);

    qint64 plafonds = 0;
    for (const ProgressionBudget &suivi : suivis) {
        plafonds += suivi.budget.plafond;
    }
    const qint64 reste = m_service_budget->reste_a_depenser(aujourdhui);

    // --- l'état vide -----------------------------------------------------------
    // La règle : rien à montrer quand la période est vide ET qu'aucun budget n'existe. Un
    // seul des deux ne suffit pas — des budgets sans opération sont une situation normale
    // (on vient de les poser), et des opérations sans budget aussi.
    const bool completement_vide = totaux.est_vide() && plafonds == 0;
    m_rangee_kpi->setVisible(!completement_vide);
    m_bloc_vide->setVisible(completement_vide);
    // Sans aucune donnée, le bloc d'accueil dit deja qu'il n'y a rien a suivre : la carte
    // « Suivi des budgets » n'a rien a y ajouter et disparait avec le reste.
    if (m_bloc_budgets != nullptr && completement_vide) {
        m_bloc_budgets->setVisible(false);
    }
    if (m_bloc_alerte != nullptr && completement_vide) {
        m_bloc_alerte->setVisible(false);
    }
    m_bloc_alerte->setVisible(!completement_vide);

    // --- les quatre indicateurs -------------------------------------------------
    m_revenus->setText(formater_montant(totaux.revenus));
    m_depenses->setText(formater_montant(totaux.depenses));
    m_flux_net->setText(formater_montant(totaux.flux_net()));
    m_budget_restant->setText(formater_montant(reste));

    // La période est écrite une fois, en clair : les quatre indicateurs portent tous sur le
    // même intervalle, et l'utilisateur doit pouvoir le vérifier d'un coup d'œil.
    const QString libelle_periode =
        totaux.debut.isValid()
            ? tr("du %1 au %2")
                  .arg(QLocale(QLocale::French).toString(totaux.debut, QStringLiteral("d MMM")),
                       QLocale(QLocale::French).toString(totaux.fin, QStringLiteral("d MMM yyyy")))
            : QString();
    m_precision_revenus->setText(libelle_periode.isEmpty()
                                     ? en_operations(totaux.nombre_operations)
                                     : tr("%1, %2").arg(en_operations(totaux.nombre_operations),
                                                        libelle_periode));
    m_precision_depenses->setText(totaux.est_vide() ? tr("aucune opération sur la période")
                                                    : m_precision_revenus->text());

    // Le flux net : le SIGNE s'écrit dans le texte, la couleur ne fait que le souligner.
    const qint64 flux = totaux.flux_net();
    Theme::appliquer_variante(m_flux_net, flux < 0 ? QStringLiteral("montantKpiNegatif")
                                                    : QStringLiteral("montantKpiPositif"));
    m_precision_flux->setText(flux == 0
                                  ? tr("revenus et dépenses à l'équilibre")
                                  : (flux > 0 ? tr("les revenus dépassent les dépenses")
                                              : tr("les dépenses dépassent les revenus")));

    // --- les variations ---------------------------------------------------------
    // Une variation ne s'affiche que si la période précédente contient des opérations : un
    // pourcentage calculé sur une période vide n'existe pas.
    const bool comparaison_possible = !precedents.est_vide();

    m_variation_revenus->setVisible(comparaison_possible && precedents.revenus > 0);
    m_variation_revenus->setText(comparaison_possible
                                     ? texte_variation(totaux.revenus, precedents.revenus)
                                     : QString());

    m_variation_depenses->setVisible(comparaison_possible && precedents.depenses > 0);
    m_variation_depenses->setText(comparaison_possible
                                      ? texte_variation(totaux.depenses, precedents.depenses)
                                      : QString());

    // Pour le flux net, un pourcentage n'aurait pas de sens (le flux peut changer de signe).
    // On écrit donc la valeur de la période précédente, ce qui est vérifiable.
    m_variation_flux->setVisible(comparaison_possible);
    m_variation_flux->setText(comparaison_possible
                                  ? tr("période précédente : %1")
                                        .arg(formater_montant(precedents.flux_net()))
                                  : QString());

    // --- le budget ---------------------------------------------------------------
    if (plafonds > 0) {
        const int pourcentage = static_cast<int>((totaux.depenses * 100 + plafonds / 2) / plafonds);
        m_progression->setValue(qBound(0, pourcentage, 100));
        m_progression->setVisible(true);
        Theme::appliquer_variante(
            m_progression,
            pourcentage >= 100 ? QStringLiteral("barreDepassee")
                               : (pourcentage >= SEUIL_ALERTE ? QStringLiteral("barreAvertissement")
                                                             : QStringLiteral("barrePositive")));
        m_precision_budget->setText(tr("%1 % de %2 de budgets consommés")
                                        .arg(pourcentage)
                                        .arg(formater_montant(plafonds)));
    } else {
        m_progression->setValue(0);
        m_progression->setVisible(false);
        m_precision_budget->setText(tr("aucun budget défini"));
    }
    // Le rouge seulement quand le reste est négatif, et le mot « dépassement » avec :
    // la couleur ne porte jamais l'information seule.
    Theme::appliquer_variante(m_budget_restant, reste < 0 ? QStringLiteral("montantKpiNegatif")
                                                           : QStringLiteral("montantKpi"));

    // --- les alertes --------------------------------------------------------------
    m_alertes->clear();
    int depasses = 0;
    int approches = 0;
    for (const ProgressionBudget &suivi : suivis) {
        if (suivi.est_depasse()) {
            ++depasses;
            m_alertes->addItem(tr("%1 — dépassé de %2")
                                   .arg(suivi.budget.nom,
                                        formater_montant(suivi.depense - suivi.budget.plafond)));
        } else if (suivi.pourcentage() >= SEUIL_ALERTE) {
            ++approches;
            m_alertes->addItem(tr("%1 — %2 % du plafond").arg(suivi.budget.nom).arg(
                suivi.pourcentage()));
        }
    }

    // --- le suivi budget par budget ------------------------------------------------
    m_suivi_budgets->clear();
    if (suivis.isEmpty()) {
        m_suivi_budgets->addItem(tr("Aucun budget défini pour cette période."));
    } else {
        for (const ProgressionBudget &suivi : suivis) {
            // La ligne dit tout : le nom, ce qui est consommé, le plafond, le pourcentage.
            // Pas de couleur seule : le pourcentage est écrit.
            m_suivi_budgets->addItem(tr("%1 — %2 sur %3 (%4 %)")
                                         .arg(suivi.budget.nom,
                                              formater_montant(suivi.depense),
                                              formater_montant(suivi.budget.plafond))
                                         .arg(suivi.pourcentage()));
        }
    }

    if (depasses == 0 && approches == 0) {
        m_texte_alertes->setText(suivis.isEmpty()
                                     ? tr("Rien à surveiller : aucun budget n'est défini.")
                                     : tr("Aucun budget dépassé, aucun budget proche de son "
                                          "plafond. Tout va bien."));
        m_alertes->setVisible(false);
    } else {
        const int total_alertes = depasses + approches;
        m_texte_alertes->setText(total_alertes == 1
                                     ? tr("1 budget à surveiller.")
                                     : tr("%1 budgets à surveiller.").arg(total_alertes));
        m_alertes->setVisible(!m_rangee_compacte);
    }

    // Les deux listes prennent la hauteur de leur contenu, jamais 140 px pour deux lignes :
    // c'est ce qui laissait deux grands cadres vides sous les indicateurs (mesure du
    // 1440 x 900). Le plafond de 140 px reste la borne haute.
    for (QListWidget *liste : {m_alertes, m_suivi_budgets}) {
        if (liste != nullptr) {
            const int lignes = qMax(1, liste->count());
            liste->setMaximumHeight(qMin(140, 10 + 26 * lignes));
        }
    }
}

// S10 : onglet séparé, décidé pour conserver les KPI lisibles à 960 × 600.
void PageTableauDeBord::installer_analyses(ServiceTransaction *transactions,
                                            ServiceCategorie *categories)
{
    if (m_analyses || !transactions) {
        return;
    }
    QTabWidget *onglets = findChild<QTabWidget *>(QStringLiteral("onglets_tableau_de_bord"));
    if (!onglets) {
        QWidget *chiffres = findChild<QWidget *>(QStringLiteral("contenu_chiffres"));
        if (!chiffres || !layout()) {
            return;
        }
        layout()->removeWidget(chiffres);
        onglets = new QTabWidget(this);
        onglets->setObjectName(QStringLiteral("onglets_tableau_de_bord"));
        onglets->addTab(chiffres, tr("Chiffres"));
        layout()->addWidget(onglets);
    }
    m_analyses = new PageAnalyses(transactions, categories, onglets);
    onglets->addTab(m_analyses, tr("Analyses"));
    connect(m_analyses, &PageAnalyses::jour_choisi, this, &PageTableauDeBord::jour_choisi);
    connect(onglets, &QTabWidget::currentChanged, this, [this, onglets](int index) {
        if (onglets->widget(index) == m_analyses) {
            m_analyses->rafraichir_si_necessaire();
        }
    });
}
void PageTableauDeBord::invalider_analyses()
{
    if (m_analyses) {
        m_analyses->invalider();
        if (m_analyses->isVisible()) {
            m_analyses->rafraichir_si_necessaire();
        }
    }
}
