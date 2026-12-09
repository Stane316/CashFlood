// ----------------------------------------------------------------------------
// page_tableau_de_bord.cpp
// Rôle    : implementation de page_tableau_de_bord.h (BO-8, S9b).
// Module  : BO-8 (tableau de bord)   Auteur : Stane   Date : 07/12/2026
// ----------------------------------------------------------------------------
#include "page_tableau_de_bord.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QProgressBar>
#include <QTabWidget>
#include <QVBoxLayout>

#include "core/formatage_montant.h"
#include "core/modele/progression_budget.h"
#include "core/services/service_budget.h"
#include "ui/composants.h"
#include "ui/graphiques/graphiques.h"
#include "ui/jetons.h"
#include "ui/theme.h"

namespace
{
// Les seuils de la progression d'ensemble. Ils sont ici, une seule fois, et la recette les
// nomme : ce sont les memes que la page Budgets pour une ligne (80 % d'alerte), donc l'ecran
// d'accueil et la page de detail ne peuvent pas dire deux choses differentes.
const int SEUIL_ALERTE = 80;
} // namespace

PageTableauDeBord::PageTableauDeBord(ServiceBudget *service_budget, QWidget *parent)
    : QWidget(parent)
    , m_service_budget(service_budget)
{
    setObjectName(QStringLiteral("PageTableauDeBord"));
    construire_interface();

    // Le rafraichissement est piloté par les SIGNaux des services que la fenêtre branche
    // (elle seule les connaît tous). Ici, on ne pose qu'un point d'entrée public.
    rafraichir();
}

QWidget *PageTableauDeBord::carte_chiffre(const QString &libelle, QLabel **valeur,
                                          QLabel **precision)
{
    // On ne renomme PAS la carte : la feuille de style du produit vise `QFrame#carte`, et un
    // nom d'objet different la laissait sans fond ni bordure — mesure du 07/12, les trois
    // chiffres flottaient sur le fond de la page au lieu d'etre poses sur une carte.
    QFrame *carte = Composants::carte(this);

    QVBoxLayout *colonne = new QVBoxLayout(carte);
    // Marges m (12) et non l (16) : mesure du 07/12 en 960 x 600, la page debordait de 17 px
    // et le bas du bloc « Alertes » etait coupe. Ces quatre pixels par carte, multiplies par
    // trois cartes et deux blocs, rendent la page entiere dans la plus petite fenetre permise.
    colonne->setContentsMargins(Jetons::Espace::m, Jetons::Espace::m,
                                Jetons::Espace::m, Jetons::Espace::m);
    colonne->setSpacing(Jetons::Espace::xs);

    QLabel *titre = new QLabel(libelle, carte);
    Theme::appliquer_variante(titre, QStringLiteral("etiquetteSecondaire"));
    colonne->addWidget(titre);

    // La valeur : grand, et en chiffres tabulaires (critere 5 de M8-U). C'est le seul chiffre
    // que l'oeil doit trouver en un dixieme de seconde.
    QLabel *chiffre = new QLabel(QStringLiteral("—"), carte);
    chiffre->setObjectName(libelle == QStringLiteral("Total dépensé ce mois")
                               ? QStringLiteral("total_depenses")
                               : (libelle == QStringLiteral("Reste à dépenser")
                                      ? QStringLiteral("reste_a_depenser")
                                      : QStringLiteral("categorie_dominante")));
    // La police des montants (chiffres tabulaires, critere 5 de M8-U), puis la taille du grand
    // titre et le gras : police_montants() rend une police deja choisie, on ne fait que la
    // mettre a l'echelle du chiffre.
    QFont police = Composants::police_montants();
    // 24 px, pas 32 : un tableau de bord a trois chiffres cote a cote ; le 32 px du solde
    // total de la page Comptes y faisait deborder les cartes et poussait la page hors fenetre.
    police.setPointSize(Jetons::Typo::titre);
    police.setBold(true);
    chiffre->setFont(police);
    Theme::appliquer_variante(chiffre, QStringLiteral("textePrincipal"));
    colonne->addWidget(chiffre);

    QLabel *detail = new QLabel(QString(), carte);
    Theme::appliquer_variante(detail, QStringLiteral("etiquetteSecondaire"));
    detail->setWordWrap(true);
    colonne->addWidget(detail);

    colonne->addStretch(1);
    *valeur = chiffre;
    *precision = detail;
    return carte;
}

QWidget *PageTableauDeBord::bloc(const QString &titre, QWidget *contenu)
{
    QFrame *carte = Composants::carte(this);
    QVBoxLayout *colonne = new QVBoxLayout(carte);
    colonne->setContentsMargins(Jetons::Espace::m, Jetons::Espace::m,
                                Jetons::Espace::m, Jetons::Espace::m);
    colonne->setSpacing(Jetons::Espace::xs);

    QLabel *etiquette = new QLabel(titre, carte);
    QFont police = etiquette->font();
    police.setPointSize(Jetons::Typo::sous_titre);
    police.setBold(true);
    etiquette->setFont(police);
    Theme::appliquer_variante(etiquette, QStringLiteral("textePrincipal"));
    colonne->addWidget(etiquette);
    colonne->addWidget(contenu);
    colonne->addStretch(1);
    return carte;
}

void PageTableauDeBord::construire_interface()
{
    // La colonne des trois blocs. Elle n'est plus posee directement sur la page : BO-1
    // (S11a) en fait le premier onglet quand les graphiques existent, et la laisse telle
    // quelle quand ils n'existent pas. Aucun bloc de S9b n'est modifie pour autant.
    QVBoxLayout *page = new QVBoxLayout();
    page->setContentsMargins(Jetons::Espace::l, Jetons::Espace::l, Jetons::Espace::l,
                             Jetons::Espace::l);
    page->setSpacing(Jetons::Espace::s);

    // --- Bloc 1 : les trois chiffres -----------------------------------------------
    QWidget *rangee = new QWidget(this);
    rangee->setObjectName(QStringLiteral("bloc_chiffres"));
    QHBoxLayout *chiffres = new QHBoxLayout(rangee);
    chiffres->setContentsMargins(0, 0, 0, 0);
    chiffres->setSpacing(Jetons::Espace::l);
    chiffres->addWidget(carte_chiffre(QStringLiteral("Total dépensé ce mois"), &m_total_depenses,
                                      &m_precision_total));
    chiffres->addWidget(carte_chiffre(QStringLiteral("Reste à dépenser"), &m_reste_a_depenser,
                                      &m_precision_reste));
    chiffres->addWidget(carte_chiffre(QStringLiteral("Catégorie la plus consommée"),
                                      &m_categorie_dominante, &m_precision_categorie));
    page->addWidget(rangee);

    // --- Bloc 2 : la progression d'ensemble ----------------------------------------
    QWidget *contenu_progression = new QWidget(this);
    QVBoxLayout *colonne_progression = new QVBoxLayout(contenu_progression);
    colonne_progression->setContentsMargins(0, 0, 0, 0);
    colonne_progression->setSpacing(Jetons::Espace::xs);

    m_progression = new QProgressBar(contenu_progression);
    m_progression->setObjectName(QStringLiteral("progression_globale"));
    m_progression->setRange(0, 100);
    m_progression->setValue(0);
    m_progression->setTextVisible(false);
    m_progression->setFixedHeight(10);
    colonne_progression->addWidget(m_progression);

    m_texte_progression = new QLabel(contenu_progression);
    Theme::appliquer_variante(m_texte_progression, QStringLiteral("etiquetteSecondaire"));
    colonne_progression->addWidget(m_texte_progression);

    page->addWidget(bloc(QStringLiteral("Progression d'ensemble"), contenu_progression));

    // --- Bloc 3 : les alertes de depassement ---------------------------------------
    QWidget *contenu_alertes = new QWidget(this);
    QVBoxLayout *colonne_alertes = new QVBoxLayout(contenu_alertes);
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
    // SPRINT 04 (cause n° 6 de la methode) : un MAXIMUM de 120 px, pose le 07/12 « pour que
    // ca tienne ». Un maximum interdit a l'ecran large d'utiliser sa hauteur. Mesure du
    // 10/12 : a 1440 x 900, 340 px attendaient sous le dernier bloc et la liste restait
    // coincee a 120. Il est retire (voir plus bas pourquoi pas remplace par un minimum).
    // Un minimum de 120 px a d'abord ete essaye : il faisait deborder l'onglet a 960 x 600
    // (mesure : un widget rogne, la page demandant plus que ses 341 px). Le maximum comme le
    // minimum sont donc retires : la hauteur de la liste vient de l'etirement du bloc, qui la
    // fait grandir a 1440 x 900 et la laisse se reduire dans la petite fenetre sans jamais
    // rien couper. Un QListWidget sait deja defiler quand il manque de place.
    colonne_alertes->addWidget(m_alertes);

    // SPRINT 04 (cause n° 1) : le ressort terminal de l'onglet « Chiffres » est CONSERVE --
    // un tableau de bord court garde son contenu en haut, c'est voulu -- mais il ne prend
    // plus le dernier centieme de pixel disponible. Il appartient desormais au bloc des
    // alertes (`bloc(..., 1)`), qui est le seul contenu de la page dont la hauteur n'est pas
    // dictee par son texte : une liste d'alertes peut en contenir vingt. Resultat : le vide
    // tombe dans une carte qui sert a quelque chose, pas dans le vide.
    page->addWidget(bloc(QStringLiteral("Alertes de dépassement"), contenu_alertes), 1);
    page->addStretch(0);

    // --- BO-1 (S11a) : les graphiques, sous garde ----------------------------------
    // Sans Qt Charts, il ne doit y avoir NI onglet, NI zone vide : la page reste celle
    // de S9b, et une ligne dit pourquoi les graphiques sont absents (risque R-2 du
    // Dossier 01 : le produit ne doit jamais cesser de se configurer ni de s'ouvrir).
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
        // SPRINT 04 (cause n° 2) : facteur d'etirement EXPLICITE sur la zone principale.
        // Sans lui, la place disponible dependait de la politique de taille interne du
        // QTabWidget : ca marchait, mais rien ne le disait. Ici, c'est ecrit.
        racine->addWidget(onglets, 1);
    } else {
        m_texte_sans_graphiques = new QLabel(Graphiques::message_indisponible(), this);
        m_texte_sans_graphiques->setObjectName(QStringLiteral("texte_sans_graphiques"));
        Theme::appliquer_variante(m_texte_sans_graphiques,
                                   QStringLiteral("etiquetteSecondaire"));
        m_texte_sans_graphiques->setWordWrap(true);
        // La ligne se pose DANS la colonne des chiffres, juste sous les alertes. Ajoutee
        // apres le widget, elle flottait en bas de page, a 250 px de ce qu'elle explique
        // (mesure du 08/12) : une explication loin de son sujet ne s'explique plus.
        page->insertWidget(page->count() - 1, m_texte_sans_graphiques);
        racine->addWidget(contenu_chiffres);
    }
}

void PageTableauDeBord::rafraichir()
{
    // Les graphiques suivent la page : ils sont relus au meme moment qu'elle, donc un
    // tableau de bord qui vient de voir une depense ne montre jamais un camembert de la
    // veille. Sans le module, cet appel ne fait rien (Graphiques::rafraichir).
    Graphiques::rafraichir(m_vue_graphiques);

    // Une page sans service (fenetre construite sans base) affiche des tirets, jamais un
    // plantage : c'est le cas de la page « Mes comptes » quand la base n'a pas pu s'ouvrir.
    if (m_service_budget == nullptr) {
        return;
    }

    const QDate aujourdhui = QDate::currentDate();
    const qint64 total = m_service_budget->total_depenses(aujourdhui);
    const qint64 reste = m_service_budget->reste_a_depenser(aujourdhui);
    const ServiceBudget::CategorieConsommee categorie =
        m_service_budget->categorie_la_plus_consommee(aujourdhui);
    const QList<ProgressionBudget> suivis = m_service_budget->progressions(aujourdhui);

    // --- les trois chiffres ---
    m_total_depenses->setText(formater_montant(total));
    m_reste_a_depenser->setText(formater_montant(reste));

    // Le reste peut etre negatif (les depassements comptent) : on le dit en rouge, comme un
    // solde negatif ailleurs dans le produit, et on explique pourquoi.
    Theme::appliquer_variante(m_reste_a_depenser,
                              reste < 0 ? QStringLiteral("couleurNegative")
                                        : QStringLiteral("textePrincipal"));

    qint64 plafonds = 0;
    for (const ProgressionBudget &suivi : suivis) {
        plafonds += suivi.budget.plafond;
    }
    m_precision_total->setText(plafonds > 0
                                   ? tr("sur %1 de budgets")
                                         .arg(formater_montant(plafonds))
                                   : tr("aucun budget défini"));
    m_precision_reste->setText(reste < 0 ? tr("dépassement global") : tr("tous budgets confondus"));

    if (categorie.id == 0) {
        m_categorie_dominante->setText(tr("Aucune dépense"));
        m_precision_categorie->clear();
    } else {
        // Le nom quand on l'a (le service a recu le depot des categories), le montant sinon :
        // on n'affiche jamais un identifiant.
        m_categorie_dominante->setText(categorie.nom.isEmpty()
                                           ? formater_montant(categorie.montant)
                                           : categorie.nom);
        m_precision_categorie->setText(
            categorie.nom.isEmpty()
                ? tr("catégorie n° %1").arg(categorie.id)
                : tr("%1 de dépenses").arg(formater_montant(categorie.montant)));
    }

    // --- la progression d'ensemble ---
    // Un pourcentage d'ensemble, c'est le total depense rapporte aux plafonds. Sans budget, il
    // n'y a rien a comparer : la barre reste a 0 et le texte le dit.
    if (plafonds > 0) {
        const int pourcentage = static_cast<int>((total * 100 + plafonds / 2) / plafonds);
        m_progression->setValue(qBound(0, pourcentage, 100));
        m_texte_progression->setText(tr("%1 % des budgets consommés sur la période en cours.")
                                         .arg(pourcentage));
    } else {
        m_progression->setValue(0);
        m_texte_progression->setText(
            tr("Aucun budget défini : créez-en un pour suivre votre progression."));
    }

    // --- les alertes ---
    m_alertes->clear();
    int depasses = 0;
    int approches = 0;
    for (const ProgressionBudget &suivi : suivis) {
        if (suivi.est_depasse()) {
            ++depasses;
            m_alertes->addItem(
                tr("%1 — dépassé de %2")
                    .arg(suivi.budget.nom,
                         formater_montant(suivi.depense - suivi.budget.plafond)));
        } else if (suivi.pourcentage() >= SEUIL_ALERTE) {
            ++approches;
            m_alertes->addItem(tr("%1 — %2 % du plafond").arg(suivi.budget.nom).arg(
                suivi.pourcentage()));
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
        // Le pluriel est ecrit ici : le produit ne charge aucun fichier .qm, donc la forme
        // « %n budget(s) » s'afficherait telle quelle, avec ses parentheses.
        m_texte_alertes->setText(total_alertes == 1
                                     ? tr("1 budget à surveiller.")
                                     : tr("%1 budgets à surveiller.").arg(total_alertes));
        m_alertes->setVisible(true);
        // Une seule ligne par budget : la liste ne prend jamais plus de 3 lignes de haut, pour
        // ne pas pousser la page hors de la fenetre en 960 x 600 (mesure du 07/12).
        m_alertes->setMaximumHeight(qMin(3, total_alertes) * 24 + 6);
    }
}
