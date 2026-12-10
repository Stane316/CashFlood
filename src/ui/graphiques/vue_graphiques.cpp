// ----------------------------------------------------------------------------
// vue_graphiques.cpp
// Rôle    : les deux graphiques du tableau de bord (BO-1, S11b).
// Module  : BO-1 (graphiques sous garde)   Auteur : Stane   Date : 08/12/2026
//
// Le camembert et les barres ne lisent AUCUNE donnee par elles-memes : tout vient de
// ServiceBudget (S9a pour les chiffres, S11b pour les deux series). La vue ne fait que
// dessiner — c'est la regle du produit : pas de SQL dans l'interface, et une somme qui
// vit dans une page ne se teste pas.
//
// Tout le fichier est sous #ifdef : sans Qt Charts il n'est meme pas compile
// (graphiques.pri ne l'ajoute pas a SOURCES).
// ----------------------------------------------------------------------------
#ifdef CASHFLOOD_AVEC_GRAPHIQUES

#include "ui/graphiques/vue_graphiques.h"

#include <QBrush>
#include <QCheckBox>
#include <QCursor>
#include <QToolTip>
#include <QColor>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QTimer>
#include <QListWidget>
#include <QSignalBlocker>
#include <QGraphicsSimpleTextItem>
#include <limits>
#include <QVBoxLayout>

#include <QtCharts/QAbstractAxis>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QValueAxis>

#include "core/formatage_montant.h"
#include "ui/graphiques/pourcentage_s22.h"
#include "core/modele/palette_categories.h"
#include "core/services/service_budget.h"
#include "ui/composants.h"
#include "ui/jetons.h"
#include "ui/theme.h"

QT_CHARTS_USE_NAMESPACE

namespace
{

// Le nombre de mois des barres. Six : un semestre se lit d'un coup d'oeil, et c'est la
// meme fenetre que la periode budgetaire d'un mois vue de haut.
const int MOIS_AFFICHES = 6;

// Sprint 04 : hauteur minimale d'une figure (px). Nommee, jamais en clair dans le code :
// c'est la meme valeur pour les deux graphiques, et la recette la cite.
const int HAUTEUR_MINIMALE_GRAPHIQUE = 220;

// Sprint 04 : ce qu'il faut de largeur pour qu'une etiquette de mois tienne entiere, et le
// nombre de mois qu'on ne descend jamais en dessous (trois, sinon la courbe ne veut plus rien
// dire). Voir VueGraphiques::mois_a_afficher().
// 62 px : mesure du 10/12 -- a 50 px par colonne « sept. » etait coupe, a 62 il tient
// entier (Qt garde une marge de chaque cote de l'etiquette). Avec cette valeur le nombre de
// mois tombe juste aux trois tailles de la recette : 6 a 1440 x 900, 5 a 1100 x 720,
// 4 a 960 x 600.
const int LARGEUR_MINIMALE_ETIQUETTE = 62;
const int LARGEUR_AXE_VALEURS = 110;
const int MOIS_AFFICHES_MIN = 3;

// Sprint 04 : largeur de carte en dessous de laquelle la legende du camembert passe sous la
// figure (px). Mesure du 10/12 : a 386 px, « Alimentation (100 %) » etait coupe a droite.
const int LARGEUR_LEGENDE_A_DROITE = 500;

QString pourcentage_lisible(int centiemes)
{
    return QStringLiteral("%1,%2 %").arg(centiemes / 100).arg(centiemes % 100, 2, 10, QLatin1Char('0'));
}
QString nom_du_mois(int mois)
{
    static const char *const noms[] = {"janv.", "févr.", "mars", "avr.", "mai", "juin",
                                       "juil.", "août", "sept.", "oct.", "nov.", "déc."};
    if (mois < 1 || mois > 12) {
        return QString();
    }
    return QString::fromUtf8(noms[mois - 1]);
}

// BO-4 (10/12) : les couleurs que Qt Charts ne prend PAS dans la palette de l'application.
// QChart a son propre jeu (ChartThemeLight) : titres, légendes et axes restaient donc sur des
// gris sombres. Mesuré sur la capture en sombre du 10/12 : le texte de légende sortait en
// rgb(64,64,68) sur un fond rgb(18,21,27), soit 1,88:1 — illisible, et très en dessous du 3:1
// que le produit tient partout ailleurs. Ces quatre teintes viennent du thème, jamais d'ici.
void appliquer_couleurs_du_theme(QChart *graphique)
{
    const QColor texte(Theme::textePrincipal());
    const QColor secondaire(Theme::texteSecondaire());
    const QColor grille(Theme::bordure());

    graphique->setTitleBrush(QBrush(texte));
    graphique->setBackgroundBrush(QBrush(QColor(Theme::fondSurface())));
    graphique->legend()->setLabelColor(texte);

    for (QAbstractAxis *axe : graphique->axes()) {
        axe->setLabelsColor(secondaire);
        axe->setLinePenColor(grille);
        axe->setGridLineColor(grille);
        axe->setMinorGridLineColor(grille);
        axe->setTitleBrush(QBrush(secondaire));
    }
}
} // namespace

VueGraphiques::VueGraphiques(ServiceBudget *service, QWidget *parent)
    : QWidget(parent)
    , m_service(service)
{
    // Le nom d'objet sert a la recette et aux tests : c'est lui qui prouve que l'onglet
    // existe quand le module est la, et qu'il n'existe pas sinon.
    setObjectName(QStringLiteral("vue_graphiques"));
    construire_interface();
    rafraichir();

    // BO-4 (10/12) : les deux graphiques prennent leurs couleurs dans le theme au moment ou
    // ils sont construits (Theme::positif(), Theme::negatif(), Theme::bordureInteraction()).
    // Le signal du socle les reconstruit donc, sinon un passage en sombre laissait des séries
    // et des grilles aux couleurs de l'ancien mode. Objet de contexte : la vue.
    connect(Theme::notificateur(), &NotificateurTheme::theme_change, this,
            &VueGraphiques::rafraichir);
}

void VueGraphiques::construire_interface()
{
    QVBoxLayout *racine = new QVBoxLayout(this);
    racine->setContentsMargins(Jetons::Espace::l, Jetons::Espace::l, Jetons::Espace::l,
                               Jetons::Espace::l);
    racine->setSpacing(Jetons::Espace::s);

    // La ligne d'etat sert aux cas ou il n'y a rien a dessiner (base absente, aucune
    // donnee). Elle est vide — donc invisible — le reste du temps.
    m_texte_etat = new QLabel(this);
    m_texte_etat->setObjectName(QStringLiteral("etat_graphiques"));
    Theme::appliquer_variante(m_texte_etat, QStringLiteral("etiquetteSecondaire"));
    m_texte_etat->setWordWrap(true);
    m_texte_etat->setVisible(false);
    racine->addWidget(m_texte_etat);

    QHBoxLayout *rangee = new QHBoxLayout();
    rangee->setContentsMargins(0, 0, 0, 0);
    rangee->setSpacing(Jetons::Espace::l);

    // --- Carte 1 : les depenses par categorie --------------------------------
    QFrame *carte_categories = Composants::carte(this);
    QVBoxLayout *colonne_categories = new QVBoxLayout(carte_categories);
    colonne_categories->setContentsMargins(Jetons::Espace::m, Jetons::Espace::m,
                                           Jetons::Espace::m, Jetons::Espace::m);
    colonne_categories->setSpacing(Jetons::Espace::xs);

    m_titre_categories = new QLabel(tr("Dépenses par catégorie — période en cours"),
                                    carte_categories);
    m_titre_categories->setObjectName(QStringLiteral("titre_graphique_categories"));
    QFont police = m_titre_categories->font();
    police.setPointSize(Jetons::Typo::sous_titre);
    police.setBold(true);
    m_titre_categories->setFont(police);
    // La couleur vient de la feuille globale par une VARIANTE : une feuille locale
    // figerait la teinte du moment et le theme sombre ne la changerait pas.
    Theme::appliquer_variante(m_titre_categories, QStringLiteral("textePrincipal"));
    colonne_categories->addWidget(m_titre_categories);

    m_vue_categories = new QChartView(carte_categories);
    m_vue_categories->setObjectName(QStringLiteral("graphique_categories"));
    static_cast<QChartView *>(m_vue_categories)->setRenderHint(QPainter::Antialiasing);
    // SPRINT 04 (cause n° 4 de la methode) : une QChartView est un QGraphicsView, dont la
    // politique par defaut laisse le widget prendre sa taille SOUHAITEE quand la place
    // manque, et ne pas grandir quand elle abonde. Mesure du 10/12 avant correction : la
    // vue restait a 531 px dans un onglet de 641 px a 1440 x 900. `Expanding` des deux
    // cotes fait exactement ce qu'on veut : la figure suit la fenetre dans les deux sens.
    m_vue_categories->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    // SPRINT 04 (cause n° 6) : le minimum n'est pas un maximum. 240 px empechait la page
    // de tenir dans 960 x 600 sans rien rogner ; 220 px -- la hauteur d'une figure encore
    // lisible avec son titre et sa legende -- suffit, et « Expanding » fait le reste.
    m_vue_categories->setMinimumHeight(HAUTEUR_MINIMALE_GRAPHIQUE);
    colonne_categories->addWidget(m_vue_categories, 1);
    m_detail_categories = new QLabel(carte_categories);
    m_detail_categories->setObjectName(QStringLiteral("detail_categories"));
    m_detail_categories->setWordWrap(true);
    m_detail_categories->setTextInteractionFlags(Qt::TextSelectableByKeyboard);
    colonne_categories->addWidget(m_detail_categories);
    m_legende_categories = new QListWidget(carte_categories);
    m_legende_categories->setObjectName(QStringLiteral("legende_categories"));
    m_legende_categories->setAccessibleName(tr("Catégories de dépenses, montant et part arrondie"));
    m_legende_categories->setMaximumHeight(105);
    m_legende_categories->setMinimumHeight(58);
    colonne_categories->addWidget(m_legende_categories);
    connect(m_legende_categories, &QListWidget::currentRowChanged, this, [this](int row) {
        QListWidgetItem *item = m_legende_categories->item(row);
        m_categorie_selectionnee = item ? item->data(Qt::UserRole).toInt() : -1;
        if (item) m_detail_categories->setText(item->data(Qt::UserRole+1).toString());
        QChart *graphique = static_cast<QChartView *>(m_vue_categories)->chart();
        if (!graphique || graphique->series().isEmpty()) return;
        QPieSeries *serie = qobject_cast<QPieSeries *>(graphique->series().first());
        if (!serie) return;
        for (int i=0;i<serie->slices().size();++i) serie->slices().at(i)->setExploded(i==row);
    });

    // --- Carte 2 : les revenus et les depenses par mois ----------------------
    QFrame *carte_mois = Composants::carte(this);
    QVBoxLayout *colonne_mois = new QVBoxLayout(carte_mois);
    colonne_mois->setContentsMargins(Jetons::Espace::m, Jetons::Espace::m, Jetons::Espace::m,
                                     Jetons::Espace::m);
    colonne_mois->setSpacing(Jetons::Espace::xs);

    m_titre_mois = new QLabel(tr("Revenus et dépenses par mois"), carte_mois);
    m_titre_mois->setObjectName(QStringLiteral("titre_graphique_mois"));
    m_titre_mois->setFont(police);
    Theme::appliquer_variante(m_titre_mois, QStringLiteral("textePrincipal"));
    colonne_mois->addWidget(m_titre_mois);

    m_vue_mois = new QChartView(carte_mois);
    m_vue_mois->setObjectName(QStringLiteral("graphique_mois"));
    static_cast<QChartView *>(m_vue_mois)->setRenderHint(QPainter::Antialiasing);
    m_vue_mois->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);   // cause n° 4
    m_vue_mois->setMinimumHeight(HAUTEUR_MINIMALE_GRAPHIQUE);                    // cause n° 6
    colonne_mois->addWidget(m_vue_mois, 1);
    m_detail_mois = new QLabel(tr("Sélectionnez un mois et une série."), carte_mois);
    m_detail_mois->setObjectName(QStringLiteral("detail_barres"));
    m_detail_mois->setWordWrap(true);
    colonne_mois->addWidget(m_detail_mois);
    m_liste_mois = new QListWidget(carte_mois);
    m_liste_mois->setObjectName(QStringLiteral("liste_barres"));
    m_liste_mois->setAccessibleName(tr("Mois calendaires, revenus et dépenses"));
    m_liste_mois->setMinimumHeight(58); m_liste_mois->setMaximumHeight(105);
    colonne_mois->addWidget(m_liste_mois);
    m_animation_mois = new QCheckBox(tr("Animer les barres"), carte_mois);
    m_animation_mois->setObjectName(QStringLiteral("animation_barres"));
    m_animation_mois->setToolTip(tr("Désactivée par défaut pour limiter les mouvements."));
    colonne_mois->addWidget(m_animation_mois);
    connect(m_liste_mois, &QListWidget::currentRowChanged, this, [this](int row) {
        QListWidgetItem *item = m_liste_mois->item(row);
        m_mois_selectionne = item ? item->data(Qt::UserRole).toDate() : QDate();
        m_serie_selectionnee = item ? item->data(Qt::UserRole+1).toInt() : -1;
        m_detail_mois->setText(item ? item->text() : tr("Sélectionnez un mois et une série."));
    });
    connect(m_animation_mois, &QCheckBox::toggled, this, [this](bool) {
        if (m_service) dessiner_barres(QDate::currentDate());
    });


    rangee->addWidget(carte_categories, 1);
    rangee->addWidget(carte_mois, 1);
    racine->addLayout(rangee, 1);
}

void VueGraphiques::rafraichir()
{
    if (m_service == nullptr) {
        // Une fenetre construite sans base confie un service nul : on le dit, et on
        // n'essaie pas de dessiner un camembert vide.
        m_texte_etat->setText(tr("Aucune donnée : la base n'a pas pu être ouverte."));
        m_texte_etat->setVisible(true);
        m_vue_categories->setVisible(false);
        m_vue_mois->setVisible(false);
        m_legende_categories->setVisible(false);
        m_liste_mois->setVisible(false); m_animation_mois->setEnabled(false);
        m_detail_mois->setText(tr("Aucune donnée : base indisponible."));
        m_detail_categories->setText(tr("Aucune donnée : la base n’a pas pu être ouverte."));
        return;
    }

    m_texte_etat->setVisible(false);
    m_vue_categories->setVisible(true);
    m_vue_mois->setVisible(true);

    const QDate aujourdhui = QDate::currentDate();
    dessiner_camembert(aujourdhui);
    dessiner_barres(aujourdhui);
}

void VueGraphiques::dessiner_camembert(const QDate &aujourdhui)
{
    QChartView *vue = static_cast<QChartView *>(m_vue_categories);
    const QList<ServiceBudget::DepenseCategorie> parts = m_service->depenses_par_categorie(aujourdhui);
    QChart *graphique = new QChart(); graphique->setBackgroundVisible(false);
    graphique->setMargins(QMargins(0,0,0,0)); graphique->legend()->hide();
    graphique->setAnimationOptions(QChart::NoAnimation);
    qint64 total=0; bool debordement=false;
    for(const auto &part : parts) {
        if(part.montant < 0 || part.montant > std::numeric_limits<qint64>::max()-total) { debordement=true; break; }
        total+=part.montant;
    }
    QSignalBlocker bloque(m_legende_categories); m_legende_categories->clear();
    if (parts.isEmpty() || total==0 || debordement) {
        graphique->setTitle(debordement ? tr("Montant total trop élevé pour être affiché") : tr("Aucune dépense sur la période"));
        m_detail_categories->setText(debordement ? tr("Total indisponible : dépassement de capacité.") : tr("Aucune dépense sur la période budgétaire."));
        m_titre_categories->setText(tr("Dépenses par catégorie — période en cours"));
        m_legende_categories->setVisible(false);
    } else {
        QPieSeries *serie = new QPieSeries(graphique); serie->setHoleSize(0.58); serie->setLabelsVisible(false);
        const QStringList teintes=PaletteCategories::couleurs(); int selection=-1;
        QGraphicsSimpleTextItem *centre = new QGraphicsSimpleTextItem(graphique);
        centre->setBrush(QBrush(QColor(Theme::textePrincipal())));
        QFont police = m_titre_categories->font(); police.setPointSize(14); centre->setFont(police);
        centre->setText(QStringLiteral("100 %")); centre->setAcceptedMouseButtons(Qt::NoButton);
        const auto placer_centre = [graphique,centre]() { centre->setPos(graphique->plotArea().center() - centre->boundingRect().center()); };
        connect(graphique, &QChart::plotAreaChanged, this, [placer_centre](const QRectF &){ placer_centre(); });
        connect(m_legende_categories, &QListWidget::currentRowChanged, graphique, [this,centre,placer_centre](int row) {
            auto *item=m_legende_categories->item(row); centre->setText(item ? item->data(Qt::UserRole+2).toString() : QStringLiteral("100 %")); placer_centre();
        });
        const PeriodeBudgetaire periode=m_service->periode_courante(aujourdhui);
        const QString dates=tr("du %1 au %2").arg(periode.debut().toString(QStringLiteral("dd/MM/yyyy")),periode.fin().toString(QStringLiteral("dd/MM/yyyy")));
        for(int i=0;i<parts.size();++i) {
            const auto &part=parts[i];
            const QString couleur=QColor(part.couleur).isValid() ? part.couleur : (!teintes.isEmpty() ? teintes[i%teintes.size()] : Theme::accent());
            const QString detail=tr("%1 — %2 — %3 (arrondi) — %4").arg(part.nom,formater_montant(part.montant),pourcentage_lisible(pourcentage_centiemes(part.montant,total)),dates);
            QPieSlice *tranche = new QPieSlice(part.nom,static_cast<qreal>(part.montant),serie);
            tranche->setBrush(QColor(couleur)); tranche->setPen(QPen(QColor(Theme::fondSurface()), 2)); serie->append(tranche);
            auto *item=new QListWidgetItem(m_legende_categories);
            QPixmap puce(12,12); puce.fill(QColor(couleur)); item->setIcon(QIcon(puce));
            item->setText(tr("%1 — %2 — %3").arg(part.nom,formater_montant(part.montant),pourcentage_lisible(pourcentage_centiemes(part.montant,total)))); item->setToolTip(detail); item->setData(Qt::UserRole,part.id); item->setData(Qt::UserRole+1,detail); item->setData(Qt::UserRole+2,pourcentage_lisible(pourcentage_centiemes(part.montant,total)));
            if(part.id==m_categorie_selectionnee) selection=i;
            connect(tranche, &QPieSlice::hovered, this, [this,detail,i,serie,centre,placer_centre](bool actif) {
                if(actif) { centre->setText(m_legende_categories->item(i)->data(Qt::UserRole+2).toString()); placer_centre(); m_detail_categories->setText(detail); serie->slices().at(i)->setExploded(true); }
                else { const int choix=m_legende_categories->currentRow(); serie->slices().at(i)->setExploded(i==choix); auto *item=m_legende_categories->currentItem(); centre->setText(item ? item->data(Qt::UserRole+2).toString() : QStringLiteral("100 %")); placer_centre(); m_detail_categories->setText(item ? item->data(Qt::UserRole+1).toString() : tr("Sélectionnez une catégorie dans la légende.")); }
            });
            connect(tranche, &QPieSlice::clicked, this, [this,i](){ m_legende_categories->setCurrentRow(i); });
        }
        graphique->addSeries(serie); m_legende_categories->setVisible(true);
        if(selection>=0) { m_legende_categories->setCurrentRow(selection); serie->slices().at(selection)->setExploded(true); centre->setText(m_legende_categories->item(selection)->data(Qt::UserRole+2).toString()); placer_centre(); }
        else m_categorie_selectionnee=-1;
        m_titre_categories->setText(tr("Dépenses par catégorie — %1").arg(formater_montant(total)));
        m_detail_categories->setText(selection>=0 ? m_legende_categories->item(selection)->data(Qt::UserRole+1).toString() : tr("%1 · Sélectionnez une catégorie dans la légende.").arg(dates));
    }
    appliquer_couleurs_du_theme(graphique);
    QChart *ancien=vue->chart(); vue->setChart(graphique); delete ancien;
}

int VueGraphiques::mois_a_afficher() const
{
    if (m_vue_mois == nullptr || m_vue_mois->width() <= 0) {
        return MOIS_AFFICHES_MAX;
    }

    // Mesure du 10/12 : Qt laisse environ 60 px par etiquette sur un axe de categories
    // (un nom de mois en occupe 35, le reste est la respiration entre deux). En dessous de
    // 220 px de largeur de vue, l'axe des valeurs et les marges prennent 110 px : c'est
    // cette largeur utile qui decide du nombre de mois.
    const int largeur_utile = m_vue_mois->width() - LARGEUR_AXE_VALEURS;
    const int possible = largeur_utile / LARGEUR_MINIMALE_ETIQUETTE;
    return qBound(MOIS_AFFICHES_MIN, possible, MOIS_AFFICHES_MAX);
}

void VueGraphiques::resizeEvent(QResizeEvent *evenement)
{
    QWidget::resizeEvent(evenement);
    // Les ENFANTS sont redimensionnes APRES ce signal : lire leur largeur ici donne celle
    // d'avant (mesure du 10/12 : trois mois dessines dans une fenetre de 1440 px). On repasse
    // donc une fois la mise en page faite. singleShot(0) ne coute rien et ne s'execute pas
    // dans la pile de l'evenement de redimensionnement.
    QTimer::singleShot(0, this, &VueGraphiques::ajuster_affichage);
}

void VueGraphiques::ajuster_affichage()
{
    if (!m_service) return;
    bool redessiner_les_barres = false;
    const int mois = mois_a_afficher();
    if (mois != m_mois_a_affiches) {
        m_mois_a_affiches = mois;
        redessiner_les_barres = true;
    }

    // La legende du camembert : a droite tant que la carte est large, dessous sinon.
    bool redessiner_le_camembert = false;
    const bool etroite = m_vue_categories != nullptr
                         && m_vue_categories->width() > 0
                         && m_vue_categories->width() < LARGEUR_LEGENDE_A_DROITE;
    if (etroite != m_legende_en_bas) {
        m_legende_en_bas = etroite;
        redessiner_le_camembert = true;
    }

    // Rien a redessiner : on ne reconstruit pas les figures a chaque pixel de deplacement.
    const QDate aujourdhui = QDate::currentDate();
    if (redessiner_les_barres) {
        dessiner_barres(aujourdhui);
    }
    if (redessiner_le_camembert) {
        dessiner_camembert(aujourdhui);
    }
}

void VueGraphiques::dessiner_barres(const QDate &aujourdhui)
{
    const QList<ServiceBudget::TotauxMois> mois =
        m_service->totaux_par_mois(aujourdhui, m_mois_a_affiches);

    QChart *graphique = new QChart();
    graphique->setBackgroundVisible(false);
    graphique->setMargins(QMargins(0, 0, 0, 0));
    // Aucun mouvement par défaut ; l'activation explicite concerne cette vue seulement.
    graphique->setAnimationDuration(400);
    graphique->setAnimationOptions(m_animation_mois->isChecked()
        ? QChart::SeriesAnimations : QChart::NoAnimation);
    m_animation_mois->setEnabled(true);

    QBarSet *revenus = new QBarSet(tr("Revenus"));
    QBarSet *depenses = new QBarSet(tr("Dépenses"));
    revenus->setColor(QColor(Theme::positif()));
    depenses->setColor(QColor(Theme::negatif()));

    QStringList etiquettes;
    qreal maximum = 0.0;
    for (const ServiceBudget::TotauxMois &un_mois : mois) {
        // Un montant est un qint64 en FCFA entiers (RT-01 : jamais de double pour
        // l'argent). Le graphique, lui, travaille en qreal : c'est le seul endroit ou le
        // montant est converti, et il ne sert qu'a dessiner — jamais a calculer.
        const qreal en_revenus = static_cast<qreal>(un_mois.revenus);
        const qreal en_depenses = static_cast<qreal>(un_mois.depenses);
        *revenus << en_revenus;
        *depenses << en_depenses;
        maximum = qMax(maximum, qMax(en_revenus, en_depenses));
        // SPRINT 04 : le mois SEUL. Mesure du 10/12 : « juil. 2026 » etait plus large que
        // la colonne que Qt lui donne, et Qt coupait (« juil. 2... ») -- en biais comme a
        // plat, il coupait encore. L'annee n'a pas besoin d'etre repetee six fois : elle
        // est dans le titre de l'axe, juste en dessous (voir plus bas).
        etiquettes.append(nom_du_mois(un_mois.mois));
    }

    QBarSeries *serie = new QBarSeries(graphique);
    serie->append(revenus);
    serie->append(depenses);
    graphique->addSeries(serie);

    // L'index des signaux Qt est un index de mois ; le pointeur identifie la série.
    // Les textes proviennent des qint64 du service, jamais des qreal du graphique.
    QSignalBlocker bloque(m_liste_mois);
    m_liste_mois->clear(); int ligne_selectionnee = -1;
    for (int i=0; i<mois.size(); ++i) {
        const auto &m=mois.at(i);
        const QString dates=tr("du %1 au %2").arg(m.debut.toString(QStringLiteral("dd/MM/yyyy")),m.debut.addMonths(1).addDays(-1).toString(QStringLiteral("dd/MM/yyyy")));
        for (int type=0; type<2; ++type) {
            const QString nom=type==0 ? tr("Revenus") : tr("Dépenses");
            const qint64 valeur=type==0 ? m.revenus : m.depenses;
            QListWidgetItem *item=new QListWidgetItem(tr("%1 · %2 %3 · %4 · %5").arg(nom,nom_du_mois(m.mois),QString::number(m.annee),formater_montant(valeur),dates),m_liste_mois);
            item->setData(Qt::UserRole,m.debut); item->setData(Qt::UserRole+1,type); item->setToolTip(item->text());
            if (m.debut==m_mois_selectionne && type==m_serie_selectionnee) ligne_selectionnee=2*i+type;
        }
    }
    if (ligne_selectionnee>=0) m_liste_mois->setCurrentRow(ligne_selectionnee);
    else { m_mois_selectionne=QDate(); m_serie_selectionnee=-1; }
    m_liste_mois->setVisible(!mois.isEmpty());
    m_detail_mois->setText(ligne_selectionnee>=0 ? m_liste_mois->item(ligne_selectionnee)->text() : tr("Mois calendaires : sélectionnez un mois et une série."));
    connect(serie, &QBarSeries::clicked, this, [this,mois,revenus,depenses](int index, QBarSet *ensemble) {
        if (index<0 || index>=mois.size() || (ensemble!=revenus && ensemble!=depenses)) return;
        m_liste_mois->setCurrentRow(index*2+(ensemble==depenses ? 1 : 0));
    });
    connect(serie, &QBarSeries::hovered, this, [this,mois,revenus,depenses](bool actif, int index, QBarSet *ensemble) {
        if (!actif) {
            QToolTip::hideText();
            QListWidgetItem *item=m_liste_mois->currentItem();
            m_detail_mois->setText(item ? item->text() : tr("Mois calendaires : sélectionnez un mois et une série."));
            return;
        }
        if (index<0 || index>=mois.size() || (ensemble!=revenus && ensemble!=depenses)) return;
        QListWidgetItem *item=m_liste_mois->item(index*2+(ensemble==depenses ? 1 : 0));
        if (item) { m_detail_mois->setText(item->text()); QToolTip::showText(QCursor::pos(),item->text(),m_vue_mois); }
    });

    QBarCategoryAxis *axe_x = new QBarCategoryAxis(graphique);
    axe_x->append(etiquettes);
    // L'annee, une fois, sous les mois : « 2026 », ou « 2025 - 2026 » quand les six mois
    // traversent un changement d'annee. Aucune information perdue, aucune colonne elargie.
    if (!mois.isEmpty()) {
        const int premiere = mois.first().annee;
        const int derniere = mois.last().annee;
        axe_x->setTitleText(premiere == derniere
                                ? QString::number(derniere)
                                : tr("%1 - %2").arg(premiere).arg(derniere));
    }
    graphique->addAxis(axe_x, Qt::AlignBottom);

    QValueAxis *axe_y = new QValueAxis(graphique);
    axe_y->setLabelFormat(QStringLiteral("%.0f"));
    // Un plafond a zero (aucun mouvement) laisse Qt dessiner un axe 0..1 : on impose une
    // borne utile pour que la figure reste lisible quand tout est vide.
    axe_y->setRange(0.0, maximum > 0.0 ? maximum * 1.1 : 1.0);
    graphique->addAxis(axe_y, Qt::AlignLeft);

    // Rattachement EXPLICITE. Mesure du 08/12 : sans ces deux lignes, Qt dessine les axes
    // (donc les mois et les graduations) mais AUCUNE barre — la figure avait l'air vide
    // alors que les donnees etaient la. Un graphique muet est pire qu'une erreur.
    serie->attachAxis(axe_x);
    serie->attachAxis(axe_y);

    graphique->legend()->setVisible(true);
    graphique->legend()->setAlignment(Qt::AlignBottom);

    if (maximum <= 0.0) {
        graphique->setTitle(tr("Aucun mouvement sur les mois affichés"));
    }

    appliquer_couleurs_du_theme(graphique);
    QChartView *vue = static_cast<QChartView *>(m_vue_mois);
    QChart *ancien = vue->chart();
    vue->setChart(graphique);
    delete ancien;
}

#endif // CASHFLOOD_AVEC_GRAPHIQUES
