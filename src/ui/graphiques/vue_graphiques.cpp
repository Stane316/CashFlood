// ----------------------------------------------------------------------------
// vue_graphiques.cpp
// Rôle : les deux graphiques du tableau de bord.
//
// Le camembert et les barres ne lisent AUCUNE donnee par elles-memes : tout vient de
// ServiceBudget ( pour les chiffres, pour les deux series). La vue ne fait que
// dessiner — c'est la regle du produit : pas de SQL dans l'interface, et une somme qui
// vit dans une page ne se teste pas.
//
// Tout le fichier est sous #ifdef : sans Qt Charts il n'est meme pas compile
// (graphiques.pri ne l'ajoute pas a SOURCES).
// ----------------------------------------------------------------------------
#ifdef CASHFLOOD_AVEC_GRAPHIQUES

#include "ui/graphiques/vue_graphiques.h"

#include <QBrush>
#include <QCoreApplication>
#include <QCheckBox>
#include <QPushButton>
#include <QShowEvent>
#include <QVariantAnimation>
#include <QGraphicsItem>
#include <cmath>
#include <QCursor>
#include <QToolTip>
#include <QColor>
#include <QBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QTimer>
#include <QListWidget>
#include <QSignalBlocker>
#include <QGraphicsSimpleTextItem>
#include <QGraphicsRectItem>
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

// Dessin décoratif au-dessus des tranches Qt : aucune capture de souris.
// La géométrie de hit-test des tranches reste inchangée.
class AnneauRadial : public QGraphicsItem
{
public:
    AnneauRadial(QChart *chart, QPieSeries *series) : QGraphicsItem(chart), m_chart(chart), m_series(series) {
        setAcceptedMouseButtons(Qt::NoButton); setAcceptHoverEvents(false); setZValue(5);
    }
    QRectF boundingRect() const override { return m_chart->boundingRect(); }
    QPainterPath shape() const override { return QPainterPath(); }
    void paint(QPainter *p, const QStyleOptionGraphicsItem *, QWidget *) override {
        const QRectF aire=m_chart->plotArea(); const QPointF c=aire.center();
        const qreal rayon=qMin(aire.width(),aire.height())*m_series->pieSize()/2.0;
        if (rayon<=0) return;
        p->setRenderHint(QPainter::Antialiasing); p->setPen(Qt::NoPen);
        p->setBrush(QColor(Theme::fondSurface())); p->drawEllipse(c,rayon+4,rayon+4);
        qreal somme=0; for (QPieSlice *part : m_series->slices()) somme+=part->value();
        if (somme<=0) return;
        const int actif=m_chart->property("visuel_categorie").toInt();
        const int traits=120;
        const qreal progression=m_chart->property("progression_radiale").toReal();
        for (int k=0;k<traits*progression;++k) {
            qreal cible=(k+0.5)/traits*somme, cumul=0; int index=0;
            const auto slices=m_series->slices();
            while(index+1<slices.size() && cumul+slices[index]->value()<cible) { cumul+=slices[index]->value(); ++index; }
            QColor couleur=slices[index]->brush().color();
            p->setPen(QPen(couleur,index==actif ? 3.5 : 2.5,Qt::SolidLine,Qt::RoundCap));
            const qreal angle=(-90.0 + (k+0.5)*360.0/traits)*3.14159265358979323846/180.0;
            const QPointF direction(std::cos(angle),std::sin(angle));
            const qreal ext=rayon*(0.98 + (index==actif ? 0.08*m_chart->property("allongement_radial").toReal() : 0.0));
            p->drawLine(c+direction*(rayon*0.62),c+direction*ext);
        }
    }
private: QChart *m_chart; QPieSeries *m_series;
};

// Masque de révélation : la géométrie des barres Qt est stable dès le départ,
// même pendant l'animation ; le masque ne reçoit aucun événement souris.
class VoileBarres : public QGraphicsItem
{
public:
    explicit VoileBarres(QChart *chart) : QGraphicsItem(chart), m_chart(chart) {
        setAcceptedMouseButtons(Qt::NoButton); setAcceptHoverEvents(false); setZValue(30);
    }
    QRectF boundingRect() const override { return m_chart->boundingRect(); }
    QPainterPath shape() const override { return QPainterPath(); }
    void paint(QPainter *p, const QStyleOptionGraphicsItem *, QWidget *) override {
        QRectF r=m_chart->plotArea(); r.setHeight(r.height()*(1.0-m_chart->property("progression_barres").toReal()));
        p->fillRect(r,QColor(Theme::fondSurface()));
    }
private: QChart *m_chart;
};

// Le nombre de mois des barres. Six : un semestre se lit d'un coup d'oeil, et c'est la
// meme fenetre que la periode budgetaire d'un mois vue de haut.
const int MOIS_AFFICHES = 6;

// hauteur minimale d'une figure (px). Nommee, jamais en clair dans le code :
// c'est la meme valeur pour les deux graphiques, et la recette la cite.
const int HAUTEUR_MINIMALE_GRAPHIQUE = 220;

// ce qu'il faut de largeur pour qu'une etiquette de mois tienne entiere, et le
// nombre de mois qu'on ne descend jamais en dessous (trois, sinon la courbe ne veut plus rien
// dire). Voir VueGraphiques::mois_a_afficher().
// 62 px : mesure du 10/12 -- a 50 px par colonne « sept. » etait coupe, a 62 il tient
// entier (Qt garde une marge de chaque cote de l'etiquette). Avec cette valeur le nombre de
// mois tombe juste aux trois tailles de la recette : 6 a 1440 x 900, 5 a 1100 x 720,
// 4 a 960 x 600.
const int LARGEUR_MINIMALE_ETIQUETTE = 62;
const int LARGEUR_AXE_VALEURS = 110;
const int MOIS_AFFICHES_MIN = 3;

// largeur de carte en dessous de laquelle la legende du camembert passe sous la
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

// (10/12) : les couleurs que Qt Charts ne prend PAS dans la palette de l'application.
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

    // (10/12) : les deux graphiques prennent leurs couleurs dans le theme au moment ou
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
    static_cast<QChartView *>(m_vue_categories)->viewport()->installEventFilter(this);
    // (cause n° 4 de la methode) : une QChartView est un QGraphicsView, dont la
    // politique par defaut laisse le widget prendre sa taille SOUHAITEE quand la place
    // manque, et ne pas grandir quand elle abonde. Mesure du 10/12 avant correction : la
    // vue restait a 531 px dans un onglet de 641 px a 1440 x 900. `Expanding` des deux
    // cotes fait exactement ce qu'on veut : la figure suit la fenetre dans les deux sens.
    m_vue_categories->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    // (cause n° 6) : le minimum n'est pas un maximum. 240 px empechait la page
    // de tenir dans 960 x 600 sans rien rogner ; 220 px -- la hauteur d'une figure encore
    // lisible avec son titre et sa legende -- suffit, et « Expanding » fait le reste.
    m_vue_categories->setMinimumHeight(HAUTEUR_MINIMALE_GRAPHIQUE);

    m_detail_categories = new QLabel(carte_categories);
    m_detail_categories->setObjectName(QStringLiteral("detail_categories"));
    m_detail_categories->setWordWrap(true);
    m_detail_categories->setTextInteractionFlags(Qt::TextSelectableByKeyboard);

    m_legende_categories = new QListWidget(carte_categories);
    m_legende_categories->setObjectName(QStringLiteral("legende_categories"));
    m_legende_categories->setAccessibleName(tr("Catégories de dépenses, montant et part arrondie"));
    m_legende_categories->setMaximumHeight(105);
    m_legende_categories->setMinimumHeight(58);
    m_legende_categories->setMinimumWidth(150);
    m_legende_categories->setMaximumWidth(220);

    // La légende visible est cette liste interactive, pas la légende native du QChart
    // (celle-ci reste masquée). On la place donc réellement à droite ou sous le camembert
    // suivant la largeur de la carte.
    m_disposition_categories = new QBoxLayout(QBoxLayout::LeftToRight);
    m_disposition_categories->setContentsMargins(0, 0, 0, 0);
    m_disposition_categories->setSpacing(Jetons::Espace::xs);
    m_disposition_categories->addWidget(m_vue_categories, 1);
    m_disposition_categories->addWidget(m_legende_categories, 0);
    colonne_categories->addLayout(m_disposition_categories, 1);
    colonne_categories->addWidget(m_detail_categories);

    connect(m_legende_categories, &QListWidget::currentRowChanged, this, [this](int row) {
        QListWidgetItem *item = m_legende_categories->item(row);
        m_categorie_selectionnee = item ? item->data(Qt::UserRole).toInt() : -1;
        if (item) m_detail_categories->setText(item->data(Qt::UserRole+1).toString());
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
    m_liste_mois->setWordWrap(true);
    m_liste_mois->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_liste_mois->setResizeMode(QListView::Adjust);
    m_liste_mois->setMinimumHeight(58); m_liste_mois->setMaximumHeight(105);
    colonne_mois->addWidget(m_liste_mois);
    m_rejouer = new QPushButton(tr("Rejouer les animations"), carte_mois);
    m_rejouer->setObjectName(QStringLiteral("rejouer_graphiques"));
    colonne_mois->addWidget(m_rejouer);
    m_animation_mois = new QCheckBox(tr("Réduire les mouvements"), carte_mois);
    m_animation_mois->setObjectName(QStringLiteral("reduire_mouvements_graphiques"));
    // Contrat historique programmatique ; le contrôle visible est le bouton de rejeu.
    m_compat_animation = new QCheckBox(carte_mois);
    m_compat_animation->setObjectName(QStringLiteral("animation_barres"));
    m_compat_animation->hide();
    m_animation_mois->setToolTip(tr("Désactive les animations et le décompte."));
    colonne_mois->addWidget(m_animation_mois);
    connect(m_liste_mois, &QListWidget::currentRowChanged, this, [this](int row) {
        QListWidgetItem *item = m_liste_mois->item(row);
        m_mois_selectionne = item ? item->data(Qt::UserRole).toDate() : QDate();
        m_serie_selectionnee = item ? item->data(Qt::UserRole+1).toInt() : -1;
        m_detail_mois->setText(item ? item->text() : tr("Sélectionnez un mois et une série."));
    });
    connect(m_compat_animation, &QCheckBox::toggled, this, [this](bool active) {
        const auto option=active ? QChart::SeriesAnimations : QChart::NoAnimation;
        static_cast<QChartView *>(m_vue_categories)->chart()->setAnimationOptions(option);
        static_cast<QChartView *>(m_vue_mois)->chart()->setAnimationOptions(option);
    });
    connect(m_rejouer, &QPushButton::clicked, this, [this]() {
        if (!m_service || m_animation_mois->isChecked()) return;
        m_rejeu_en_cours = true;
        dessiner_camembert(QDate::currentDate()); dessiner_barres(QDate::currentDate());
        m_rejeu_en_cours = false;
    });
    connect(m_animation_mois, &QCheckBox::toggled, this, [this](bool reduire) {
        m_rejouer->setEnabled(!reduire && m_service);
        if (reduire && m_service) { dessiner_camembert(QDate::currentDate()); dessiner_barres(QDate::currentDate()); }
    });


    rangee->addWidget(carte_categories, 1);
    rangee->addWidget(carte_mois, 1);
    racine->addLayout(rangee, 1);
}

QImage VueGraphiques::capturer_categories(const QDate &date, const QSize &taille)
{
    if (!m_service || !date.isValid() || taille.isEmpty())
        return QImage();
    dessiner_camembert(date);
    auto *vue = static_cast<QChartView *>(m_vue_categories);
    vue->setFixedSize(taille);
    vue->ensurePolished();
    QCoreApplication::processEvents();
    QPixmap capture = vue->grab();
    if (capture.isNull()) {
        QImage image(taille, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::white);
        QPainter peintre(&image);
        vue->render(&peintre);
        peintre.end();
        return image;
    }
    return capture.toImage().scaled(taille, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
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
    dessiner_barres(aujourdhui, true);
}

void VueGraphiques::dessiner_camembert(const QDate &aujourdhui)
{
    QChartView *vue = static_cast<QChartView *>(m_vue_categories);
    bool lecture_reussie = false;
    const QList<ServiceBudget::DepenseCategorie> parts = m_service->depenses_par_categorie(aujourdhui, &lecture_reussie);
    QChart *graphique = new QChart(); graphique->setBackgroundVisible(false);
    graphique->setMargins(QMargins(0,0,0,0)); graphique->legend()->hide();
    graphique->setAnimationDuration(400);
    graphique->setAnimationOptions(QChart::NoAnimation); // animation radiale pilotée séparément
    qint64 total=0; bool debordement=false;
    for(const auto &part : parts) {
        if(part.montant < 0 || part.montant > std::numeric_limits<qint64>::max()-total) { debordement=true; break; }
        total+=part.montant;
    }
    QSignalBlocker bloque(m_legende_categories); m_legende_categories->clear();
    if (!lecture_reussie || parts.isEmpty() || total==0 || debordement) {
        graphique->setTitle(!lecture_reussie ? tr("Dépenses indisponibles") : debordement ? tr("Montant total trop élevé pour être affiché") : tr("Aucune dépense sur la période"));
        m_detail_categories->setText(!lecture_reussie ? tr("Lecture impossible ou dépassement de capacité du total par catégorie. Vérifiez la base de données.") : debordement ? tr("Total indisponible : dépassement de capacité.") : tr("Aucune dépense sur la période budgétaire."));
        m_titre_categories->setText(tr("Dépenses par catégorie — période en cours"));
        m_legende_categories->setVisible(false);
    } else {
        QPieSeries *serie = new QPieSeries(graphique); serie->setHoleSize(0.58); serie->setLabelsVisible(false);
        const QStringList teintes=PaletteCategories::couleurs_etendues(); int selection=-1;
        QList<QColor> couleurs_utilisees;
        QGraphicsSimpleTextItem *centre = new QGraphicsSimpleTextItem(graphique);
        centre->setBrush(QBrush(QColor(Theme::textePrincipal())));
        QFont police = m_titre_categories->font(); police.setPointSize(14); centre->setFont(police);
        centre->setText(formater_montant(total)); centre->setAcceptedMouseButtons(Qt::NoButton);
        const auto placer_centre = [graphique,centre]() { centre->setPos(graphique->plotArea().center() - centre->boundingRect().center()); };
        connect(graphique, &QChart::plotAreaChanged, this, [placer_centre](const QRectF &){ placer_centre(); });
        graphique->setProperty("survol_categorie", -1);
        graphique->setProperty("selection_radiale", -1);
        auto *anneau = new AnneauRadial(graphique, serie);
        graphique->setProperty("progression_radiale", m_rejeu_en_cours ? 0.0 : 1.0);
        if (m_rejeu_en_cours) {
            auto *apparition=new QVariantAnimation(graphique); apparition->setDuration(600);
            apparition->setStartValue(0.0); apparition->setEndValue(1.0);
            connect(apparition, &QVariantAnimation::valueChanged, graphique, [graphique,anneau](const QVariant &v) {
                graphique->setProperty("progression_radiale",v); anneau->update();
            });
            apparition->start(QAbstractAnimation::DeleteWhenStopped);
        }
        centre->setZValue(10);
        connect(graphique, &QChart::plotAreaChanged, graphique, [anneau](const QRectF &) { anneau->update(); });
        auto *compteur = new QVariantAnimation(graphique); compteur->setDuration(450);
        compteur->setStartValue(0.0); compteur->setEndValue(1.0);
        graphique->setProperty("montant_courant", QVariant::fromValue(total));
        connect(compteur, &QVariantAnimation::valueChanged, graphique, [graphique,centre,placer_centre](const QVariant &v) {
            const qint64 depart=graphique->property("montant_depart").toLongLong();
            const qint64 fin=graphique->property("montant_fin").toLongLong();
            const long double t=v.toDouble();
            const qint64 courant=t>=1.0L ? fin : static_cast<qint64>((1.0L-t)*depart+t*fin);
            graphique->setProperty("montant_courant", QVariant::fromValue(courant));
            centre->setText(formater_montant(courant)); placer_centre();
        });
        auto *allongement = new QVariantAnimation(graphique); allongement->setDuration(180);
        graphique->setProperty("allongement_radial",0.0);
        graphique->setProperty("dernier_actif",-1);
        graphique->setProperty("visuel_categorie",-1);
        connect(allongement,&QVariantAnimation::valueChanged,graphique,[graphique,anneau](const QVariant &v) {
            graphique->setProperty("allongement_radial",v); anneau->update();
        });
        connect(allongement,&QVariantAnimation::finished,graphique,[graphique,anneau]() {
            if (graphique->property("dernier_actif").toInt()<0) { graphique->setProperty("visuel_categorie",-1); anneau->update(); }
        });
        // La surbrillance ne modifie jamais la géométrie d'une tranche : la zone de
        // hit-test Qt Charts reste stable sous un pointeur immobile.
        const auto actualiser_selection = [this,graphique,serie,anneau,compteur,allongement,centre,placer_centre,total]() {
            const int survol = graphique->property("survol_categorie").toInt();
            const int actif = survol >= 0 ? survol : m_legende_categories->currentRow();
            for (int j=0; j<serie->slices().size(); ++j) {
                auto *item=m_legende_categories->item(j);
                if (!item) continue;
                QColor teinte=item->data(Qt::UserRole+3).value<QColor>();
                QPieSlice *tranche=serie->slices().at(j);
                tranche->setBrush(teinte);
                // Pas d'alpha : l'atténuation ramenait certaines teintes sous 3:1.
                tranche->setPen(QPen(QColor(j==actif ? Theme::textePrincipal() : Theme::fondSurface()), j==actif ? 3 : 2));
            }
            graphique->setProperty("selection_radiale", m_legende_categories->currentRow());
            auto *item=m_legende_categories->item(actif);
            if (graphique->property("dernier_actif").toInt()!=actif) {
                graphique->setProperty("dernier_actif",actif);
                const qint64 cible=item ? item->data(Qt::UserRole+5).toLongLong() : total;
                compteur->stop();
                const qint64 depart=graphique->property("montant_courant").toLongLong();
                graphique->setProperty("montant_depart",QVariant::fromValue(depart));
                graphique->setProperty("montant_fin",QVariant::fromValue(cible));
                if (m_animation_mois->isChecked() || depart==cible) {
                    graphique->setProperty("montant_courant",QVariant::fromValue(cible)); centre->setText(formater_montant(cible)); placer_centre();
                } else compteur->start();
                allongement->stop();
                if (actif>=0) graphique->setProperty("visuel_categorie",actif);
                if (m_animation_mois->isChecked()) {
                    graphique->setProperty("allongement_radial",actif>=0 ? 1.0 : 0.0);
                    if (actif<0) graphique->setProperty("visuel_categorie",-1);
                } else {
                    allongement->setStartValue(actif>=0 ? 0.0 : graphique->property("allongement_radial").toReal());
                    allongement->setEndValue(actif>=0 ? 1.0 : 0.0); allongement->start();
                }
            }
            anneau->update();
            if (item) m_detail_categories->setText(item->data(Qt::UserRole+1).toString());
            else m_detail_categories->setText(tr("Sélectionnez une catégorie dans la légende."));
        };
        connect(m_legende_categories, &QListWidget::currentRowChanged, graphique, [actualiser_selection](int) { actualiser_selection(); });
        const PeriodeBudgetaire periode=m_service->periode_courante(aujourdhui);
        const QString dates=tr("du %1 au %2").arg(periode.debut().toString(QStringLiteral("dd/MM/yyyy")),periode.fin().toString(QStringLiteral("dd/MM/yyyy")));
        for(int i=0;i<parts.size();++i) {
            const auto &part=parts[i];
            const QString couleur_initiale=QColor(part.couleur).isValid() ? part.couleur : (!teintes.isEmpty() ? teintes[i%teintes.size()] : Theme::accent());
            // Correction d'affichage uniquement ; la couleur enregistrée reste intacte.
            QString couleur=PaletteCategories::teinte_lisible(couleur_initiale, Theme::fondSurface());
            auto distance = [](const QColor &a, const QColor &b) {
                qreal ha,sa,va,hb,sb,vb;
                a.getHsvF(&ha,&sa,&va); b.getHsvF(&hb,&sb,&vb);
                // Teinte circulaire, pondérée par la saturation ; tenir aussi compte
                // de la saturation et de la luminosité sans traiter le gris comme une teinte.
                qreal dh=qAbs(ha-hb); if (ha<0 || hb<0) dh=0; else dh=qMin(dh,1.0-dh);
                const qreal teinte=dh*2.0*qMin(sa,sb)*255.0;
                const qreal saturation=(sa-sb)*160.0, valeur=(va-vb)*160.0;
                return int(teinte*teinte+saturation*saturation+valeur*valeur);
            };
            auto distance_min = [&couleurs_utilisees,&distance](const QColor &c) {
                int d=3*255*255; for (const QColor &u : couleurs_utilisees) d=qMin(d,distance(c,u)); return d;
            };
            // Une couleur libre hors palette a été choisie explicitement : on la respecte.
            bool couleur_personnalisee=QColor(part.couleur).isValid();
            for (const QString &standard : teintes)
                if (QColor(standard)==QColor(part.couleur)) couleur_personnalisee=false;
            if (!couleur_personnalisee && distance_min(QColor(couleur)) < 65*65 && couleurs_utilisees.size() < teintes.size()) {
                int meilleur=-1;
                for (const QString &teinte : teintes) {
                    const QString candidat=PaletteCategories::teinte_lisible(teinte,Theme::fondSurface());
                    const int score=distance_min(QColor(candidat));
                    if (score>meilleur) { meilleur=score; couleur=candidat; }
                }
            }
            couleurs_utilisees.append(QColor(couleur));
            const QString detail=tr("%1 — %2 — %3 (arrondi) — %4").arg(part.nom,formater_montant(part.montant),pourcentage_lisible(pourcentage_centiemes(part.montant,total)),dates);
            QPieSlice *tranche = new QPieSlice(part.nom,static_cast<qreal>(part.montant),serie);
            tranche->setBrush(QColor(couleur)); tranche->setPen(QPen(QColor(Theme::fondSurface()), 2)); serie->append(tranche);
            auto *item=new QListWidgetItem(m_legende_categories);
            QPixmap puce(12,12); puce.fill(QColor(couleur)); item->setIcon(QIcon(puce));
            item->setText(tr("%1 — %2 — %3").arg(part.nom,formater_montant(part.montant),pourcentage_lisible(pourcentage_centiemes(part.montant,total)))); item->setToolTip(detail); item->setData(Qt::UserRole,part.id); item->setData(Qt::UserRole+1,detail); item->setData(Qt::UserRole+2,pourcentage_lisible(pourcentage_centiemes(part.montant,total))); item->setData(Qt::UserRole+3,QColor(couleur)); item->setData(Qt::UserRole+4,formater_montant(part.montant)); item->setData(Qt::UserRole+5,QVariant::fromValue(part.montant));
            if(part.id==m_categorie_selectionnee) selection=i;
            connect(tranche, &QPieSlice::hovered, graphique, [graphique,i,actualiser_selection](bool actif) {
                const int ancien=graphique->property("survol_categorie").toInt();
                if (actif && ancien!=i) graphique->setProperty("survol_categorie",i);
                else if (!actif && ancien==i) graphique->setProperty("survol_categorie",-1);
                else return;
                actualiser_selection();
            });
            connect(tranche, &QPieSlice::clicked, this, [this,i](){ m_legende_categories->setCurrentRow(m_legende_categories->currentRow()==i ? -1 : i); });
        }
        graphique->addSeries(serie); m_legende_categories->setVisible(true);
        if(selection>=0) {
            m_legende_categories->setCurrentRow(selection); actualiser_selection();
            const qint64 montant=parts.at(selection).montant;
            graphique->setProperty("montant_courant", QVariant::fromValue(montant));
            centre->setText(formater_montant(montant)); placer_centre();
        }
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

bool VueGraphiques::eventFilter(QObject *objet, QEvent *evenement)
{
    if (m_vue_categories && objet==static_cast<QChartView *>(m_vue_categories)->viewport() &&
        evenement->type()==QEvent::Leave) {
        QChart *chart=static_cast<QChartView *>(m_vue_categories)->chart();
        const int survol=chart->property("survol_categorie").toInt();
        m_legende_categories->setCurrentRow(-1);
        if (survol>=0 && !chart->series().isEmpty()) {
            QPieSeries *serie=qobject_cast<QPieSeries *>(chart->series().first());
            if (serie && survol<serie->slices().size()) serie->slices().at(survol)->hovered(false);
        }
    }
    return QWidget::eventFilter(objet,evenement);
}

void VueGraphiques::showEvent(QShowEvent *evenement)
{
    QWidget::showEvent(evenement);
    if (m_premiere_entree) {
        QTimer::singleShot(0, this, [this]() {
            if (!isVisible() || !m_premiere_entree) return;
            m_premiere_entree=false;
            if (m_rejouer->isEnabled()) m_rejouer->click();
        });
    }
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

    // La légende visible est la QListWidget. La décision se base sur la largeur stable de
    // sa carte (et non sur celle du graphique, qui change quand on passe en disposition
    // horizontale), pour éviter toute oscillation au seuil.
    QWidget *carte_categories = m_vue_categories ? m_vue_categories->parentWidget() : nullptr;
    const bool etroite = carte_categories != nullptr && carte_categories->width() > 0
                         && carte_categories->width() < LARGEUR_LEGENDE_A_DROITE;
    if (etroite != m_legende_en_bas) {
        m_legende_en_bas = etroite;
        if (m_disposition_categories != nullptr && m_legende_categories != nullptr) {
            m_disposition_categories->setDirection(etroite ? QBoxLayout::TopToBottom
                                                            : QBoxLayout::LeftToRight);
            m_legende_categories->setMinimumWidth(etroite ? 0 : 150);
            m_legende_categories->setMaximumWidth(etroite ? QWIDGETSIZE_MAX : 220);
            m_disposition_categories->invalidate();
            m_disposition_categories->activate();
        }
    }

    // Rien a redessiner : on ne reconstruit pas les figures a chaque pixel de deplacement.
    const QDate aujourdhui = QDate::currentDate();
    if (redessiner_les_barres) {
        dessiner_barres(aujourdhui);
    }
}

void VueGraphiques::dessiner_barres(const QDate &aujourdhui, bool animer_changement)
{
    const QList<ServiceBudget::TotauxMois> mois =
        m_service->totaux_par_mois(aujourdhui, m_mois_a_affiches);
    QString signature;
    for (const ServiceBudget::TotauxMois &m : mois) {
        signature += m.debut.toString(Qt::ISODate) + QLatin1Char(':') + QString::number(m.revenus)
            + QLatin1Char(':') + QString::number(m.depenses) + QLatin1Char(':')
            + QString::number(int(m.revenus_debordement)) + QString::number(int(m.depenses_debordement)) + QLatin1Char(';');
    }
    const bool donnees_changees = animer_changement && m_signature_barres_connue && signature!=m_signature_barres;
    m_signature_barres=signature; m_signature_barres_connue=true;
    const bool animer=(m_rejeu_en_cours || (donnees_changees && isVisible())) && !m_animation_mois->isChecked();

    QChart *graphique = new QChart();
    graphique->setBackgroundVisible(false);
    graphique->setMargins(QMargins(0, 0, 0, 0));
    // Aucun mouvement par défaut ; l'activation explicite concerne cette vue seulement.
    graphique->setAnimationDuration(400);
    graphique->setAnimationOptions(QChart::NoAnimation);
    if (animer) {
        graphique->setProperty("progression_barres",0.0);
        auto *voile = new VoileBarres(graphique);
        auto *apparition = new QVariantAnimation(graphique);
        apparition->setDuration(400); apparition->setStartValue(0.0); apparition->setEndValue(1.0);
        connect(apparition, &QVariantAnimation::valueChanged, graphique, [graphique,voile](const QVariant &v) {
            graphique->setProperty("progression_barres",v); voile->update();
        });
        connect(apparition, &QVariantAnimation::finished, graphique, [voile]() { delete voile; });
        apparition->start(QAbstractAnimation::DeleteWhenStopped);
    }
    m_animation_mois->setEnabled(true);

    QBarSet *revenus = new QBarSet(tr("Revenus"));
    QBarSet *depenses = new QBarSet(tr("Dépenses"));
    revenus->setColor(QColor(Theme::positif()));
    depenses->setColor(QColor(Theme::negatif()));

    QStringList etiquettes;
    qreal maximum = 0.0;
    for (const ServiceBudget::TotauxMois &un_mois : mois) {
        // Un montant est un qint64 en FCFA entiers (jamais de double pour
        // l'argent). Le graphique, lui, travaille en qreal : c'est le seul endroit ou le
        // montant est converti, et il ne sert qu'a dessiner — jamais a calculer.
        const qreal en_revenus = un_mois.revenus_debordement ? 0.0 : static_cast<qreal>(un_mois.revenus);
        const qreal en_depenses = un_mois.depenses_debordement ? 0.0 : static_cast<qreal>(un_mois.depenses);
        *revenus << en_revenus;
        *depenses << en_depenses;
        maximum = qMax(maximum, qMax(en_revenus, en_depenses));
        // le mois SEUL. Mesure du 10/12 : « juil. 2026 » etait plus large que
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
            const bool flux_valide = !m.revenus_debordement && !m.depenses_debordement && !((m.depenses > 0 && m.revenus < std::numeric_limits<qint64>::min() + m.depenses) ||
                                       (m.depenses < 0 && m.revenus > std::numeric_limits<qint64>::max() + m.depenses));
            const QString flux = flux_valide ? formater_montant(m.revenus - m.depenses) : tr("indisponible (dépassement)");
            const QString indisponible=tr("indisponible (dépassement)");
            const QString revenu_texte=m.revenus_debordement ? indisponible : formater_montant(m.revenus);
            const QString depense_texte=m.depenses_debordement ? indisponible : formater_montant(m.depenses);
            const QString valeur_texte=(type==0 ? m.revenus_debordement : m.depenses_debordement) ? indisponible : formater_montant(valeur);
            const QString detail=tr("%1 · %2 %3 · %4 · %5 · Revenus : %6 · Dépenses : %7 · Flux net : %8")
                .arg(nom,nom_du_mois(m.mois),QString::number(m.annee),valeur_texte,dates,
                     revenu_texte,depense_texte,flux);
            QListWidgetItem *item=new QListWidgetItem(detail,m_liste_mois);
            item->setData(Qt::UserRole,m.debut); item->setData(Qt::UserRole+1,type); item->setToolTip(item->text());
            if (m.debut==m_mois_selectionne && type==m_serie_selectionnee) ligne_selectionnee=2*i+type;
        }
    }
    if (ligne_selectionnee>=0) m_liste_mois->setCurrentRow(ligne_selectionnee);
    else { m_mois_selectionne=QDate(); m_serie_selectionnee=-1; }
    m_liste_mois->setVisible(!mois.isEmpty());
    m_detail_mois->setText(ligne_selectionnee>=0 ? m_liste_mois->item(ligne_selectionnee)->text() : tr("Mois calendaires : sélectionnez un mois et une série."));
    // Cadre superposé au dessin, sans accepter les événements : pas de changement de
    // géométrie ni de hit-test des barres Qt. L'identité associe mois ET série.
    auto *cadre = new QGraphicsRectItem(graphique);
    cadre->setData(0, QStringLiteral("surbrillance_barre"));
    cadre->setPen(QPen(QColor(Theme::textePrincipal()), 2)); cadre->setBrush(Qt::NoBrush);
    cadre->setAcceptedMouseButtons(Qt::NoButton); cadre->setAcceptHoverEvents(false); cadre->setZValue(20); cadre->hide();
    graphique->setProperty("survol_barre", -1);
    const auto placer_cadre=[this,graphique,serie,mois,maximum,cadre]() {
        int ligne=graphique->property("survol_barre").toInt();
        if (ligne<0) ligne=m_liste_mois->currentRow();
        if (ligne<0 || ligne/2>=mois.size()) { cadre->hide(); return; }
        const int index=ligne/2, type=ligne%2;
        const QRectF aire=graphique->plotArea();
        const qreal bande=aire.width()/mois.size(), groupe=bande*serie->barWidth(), largeur=groupe/2;
        if (type==0 ? mois[index].revenus_debordement : mois[index].depenses_debordement) { cadre->hide(); return; }
        const qreal valeur=static_cast<qreal>(type==0 ? mois[index].revenus : mois[index].depenses);
        const qreal plafond=maximum>0 ? maximum*1.1 : 1.0;
        const qreal hauteur=qBound(qreal(0),aire.height()*valeur/plafond,aire.height());
        if (hauteur<=0 || largeur<=0 || aire.isEmpty()) { cadre->hide(); return; }
        cadre->setRect(QRectF(aire.left()+bande*(index+0.5)-groupe/2+type*largeur,aire.bottom()-hauteur,largeur,hauteur));
        cadre->show();
    };
    connect(graphique,&QChart::plotAreaChanged,graphique,[placer_cadre](const QRectF &) { placer_cadre(); });
    connect(m_liste_mois,&QListWidget::currentRowChanged,graphique,[placer_cadre](int) { placer_cadre(); });
    connect(serie, &QBarSeries::clicked, this, [this,mois,revenus,depenses](int index, QBarSet *ensemble) {
        if (index<0 || index>=mois.size() || (ensemble!=revenus && ensemble!=depenses)) return;
        const int ligne=index*2+(ensemble==depenses ? 1 : 0);
        m_liste_mois->setCurrentRow(m_liste_mois->currentRow()==ligne ? -1 : ligne);
    });
    connect(serie, &QBarSeries::hovered, graphique, [this,mois,revenus,depenses,graphique,placer_cadre](bool actif, int index, QBarSet *ensemble) {
        if (!actif) {
            const int ligne=index*2+(ensemble==depenses ? 1 : 0);
            if (graphique->property("survol_barre").toInt()!=ligne) return;
            graphique->setProperty("survol_barre",-1); placer_cadre();
            QToolTip::hideText();
            QListWidgetItem *item=m_liste_mois->currentItem();
            m_detail_mois->setText(item ? item->text() : tr("Mois calendaires : sélectionnez un mois et une série."));
            return;
        }
        if (index<0 || index>=mois.size() || (ensemble!=revenus && ensemble!=depenses)) return;
        const int ligne=index*2+(ensemble==depenses ? 1 : 0);
        graphique->setProperty("survol_barre",ligne); placer_cadre();
        QListWidgetItem *item=m_liste_mois->item(ligne);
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
    axe_y->setLabelFormat(maximum >= 1000000000.0 ? QStringLiteral("%.2g") : QStringLiteral("%.0f"));
    // Un plafond a zero (aucun mouvement) laisse Qt dessiner un axe 0..1 : on impose une
    // borne utile pour que la figure reste lisible quand tout est vide.
    axe_y->setRange(0.0, maximum > 0.0 ? maximum * 1.1 : 1.0);
    if (maximum <= 0.0) axe_y->setTickCount(2);
    graphique->addAxis(axe_y, Qt::AlignLeft);

    // Rattachement EXPLICITE. Mesure du 08/12 : sans ces deux lignes, Qt dessine les axes
    // (donc les mois et les graduations) mais AUCUNE barre — la figure avait l'air vide
    // alors que les donnees etaient la. Un graphique muet est pire qu'une erreur.
    serie->attachAxis(axe_x);
    serie->attachAxis(axe_y);

    graphique->legend()->setVisible(true);
    graphique->legend()->setAlignment(Qt::AlignBottom);

    bool depassement = false;
    for (const ServiceBudget::TotauxMois &m : mois)
        depassement = depassement || m.revenus_debordement || m.depenses_debordement;
    if (depassement) {
        graphique->setTitle(tr("Total : dépassement"));
    } else if (maximum <= 0.0) {
        graphique->setTitle(tr("Aucun mouvement sur les mois affichés"));
    }

    appliquer_couleurs_du_theme(graphique);
    QChartView *vue = static_cast<QChartView *>(m_vue_mois);
    QChart *ancien = vue->chart();
    vue->setChart(graphique);
    delete ancien;
}

#endif // CASHFLOOD_AVEC_GRAPHIQUES
