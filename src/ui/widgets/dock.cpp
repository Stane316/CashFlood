// ----------------------------------------------------------------------------
// dock.cpp
// Role : implementation de dock.h (portage Qt du <Dock /> de React Bits).
// Module : M8-U, design I (lot S8a-v2)   Auteur : Stane   Date : 07/12/2026
// ----------------------------------------------------------------------------
#include "dock.h"

#include <QAction>
#include <QButtonGroup>
#include <QEasingCurve>
#include <QEvent>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QLinearGradient>
#include <QMenu>
#include <QFocusEvent>
#include <QKeyEvent>
#include <QKeySequence>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

#include <QStyle>
#include <QTimer>
#include <QToolButton>
#include <QVarLengthArray>
#include <QtMath>

#include "ui/jetons.h"
#include "ui/theme.h"

namespace
{
// Le dock peint a la main, hors feuille de style : il lui faut une teinte et un alpha.
// La teinte vient du theme (Theme::ombre(), Theme::reflet(), ...) ; l'alpha reste ici,
// parce qu'il decrit la PEINTURE (une ombre de 4 px, un liseré de 1 px), pas le theme.
QColor translucide(const QString &couleur, int alpha)
{
    QColor teinte(couleur);
    teinte.setAlpha(alpha);
    return teinte;
}

// Les constantes du composant d'origine, nommees (RT-15) : aucune valeur en clair dans le
// corps des fonctions. HOP, HOP_TIME et TAIL viennent telles quelles du fichier React.
// Mesure du 07/12 : a 0,40 le saut reservait 30 px de haut dans une barre de 74 px. A 0,18 il
// se voit toujours (13 px) et la page garde le reste : a 960 x 600, chaque pixel de la barre est
// un pixel de moins pour le tableau des operations, et le lot S8b doit lui en rendre.
const double HOP = 0.18;          // hauteur du saut, en fraction de la taille de l'element
const double HOP_TIME = 0.38;    // duree d'un saut, en secondes
const double REBOND = 0.36;      // restitution : l'element retombe en rebondissant
const double RATIO_ICONE = 0.58;  // part de la tuile occupee par l'icone
// Un trait de separation n'est pas une tuile : sa case fait 2 px. Mesure du 07/12 : il
// occupait une case de tuile entiere et laissait un trou de deux tailles entre la
// derniere page de travail et les reglages.
const double LARGEUR_SEPARATEUR = 2.0;

// L'etiquette de survol : hauteur de la pastille, ecart avec la tuile, marge interieure.
// Mesure du 07/12 : elle etait une fenetre separee (Qt::ToolTip) et, sur le poste de Stane, elle
// ne s'affichait qu'apres un clic — la fenetre restait derriere la fenetre principale. Elle est
// desormais PEINTE dans le dock, au-dessus de la tuile : une seule fenetre, aucun probleme
// d'empilement, et elle apparait dans une capture d'ecran comme le reste.
const int ETIQUETTE_MARGE_H = 12;   // marge interieure gauche et droite
const int ETIQUETTE_MARGE_V = 4;    // marge interieure haut et bas
const int ETIQUETTE_ECART_PX = 6;   // air entre le haut de la tuile et la pastille
const int INTERVALLE_MS = 16;    // environ 60 images par seconde
const double REPOS = 0.01;       // seuil sous lequel on considere le ressort au repos

// Une zone transparente posee sur un element : elle porte le clic, le focus, le clavier et
// le menu. Elle ne peint RIEN : tout le dessin est fait par le Dock, qui a besoin de voir
// l'ensemble pour le grossissement. Declaree dans dock.cpp mais PAS dans un namespace
// anonyme : le .h la designe par « QToolButton * », et c'est le type exact qu'on construit.
class ZoneDock : public QToolButton
{
public:
    explicit ZoneDock(QWidget *parent)
        : QToolButton(parent)
    {
        setObjectName(QStringLiteral("boutonDestination"));
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::StrongFocus);
        setMouseTracking(true);
        setAttribute(Qt::WA_NoSystemBackground);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        // Rien : le Dock peint l'element, y compris son anneau de focus.
    }
};

}  // namespace

DockNavigation::DockNavigation(QWidget *parent)
    : QWidget(parent)
    , m_elements()
    , m_zones()
    , m_groupe(new QButtonGroup(this))
    , m_minuteur(new QTimer(this))

    , m_ressort()
    , m_taille_base(36)
    , m_grossissement(52)
    , m_distance(150)
    , m_hauteur_panneau(50)
    , m_marge_bas(16)
    , m_ecart(10)
    , m_marge_interne(14.0)
    , m_arrondi(0.5)
    , m_rebond(true)
    , m_etiquettes(true)
    , m_indicateurs(true)
    , m_pastilles(true)
    , m_accent(Theme::accent())
    , m_couleur_pastille(Theme::alerte())
    , m_mouvements()
    , m_actif(-1)
    , m_survole(-1)
    , m_etiquette_epinglee(-1)
    , m_minuteur_etiquette(new QTimer(this))
    , m_pointeur_dedans(false)
    , m_focus_clavier(false)
    , m_pointeur_x(0.0)
{
    setObjectName(QStringLiteral("dockNavigation"));
    // Le widget laisse voir le fond de la fenetre : le panneau est translucide et les tuiles
    // depassent au-dessus de lui.
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_NoSystemBackground);
    setMouseTracking(true);
    setFocusPolicy(Qt::NoFocus);

    m_groupe->setExclusive(true);

    m_minuteur->setInterval(INTERVALLE_MS);
    m_minuteur->setTimerType(Qt::PreciseTimer);
    connect(m_minuteur, &QTimer::timeout, this, &DockNavigation::avancer);

    // BO-4 : le signal du socle, avec un objet de contexte (le dock lui-meme).
    connect(Theme::notificateur(), &NotificateurTheme::theme_change, this,
            &DockNavigation::rafraichir_theme);

    // L'etiquette reste affichee un instant apres un clic : on doit pouvoir lire ou l'on
    // vient d'arriver, meme si le pointeur est deja reparti.
    m_minuteur_etiquette->setSingleShot(true);
    m_minuteur_etiquette->setInterval(1600);
    // La pastille etant peinte avec les tuiles, elle n'a plus rien a cacher : on oublie
    // l'epingle et on redessine. Plus de fenetre, donc plus de fondu de fenetre non plus.
    connect(m_minuteur_etiquette, &QTimer::timeout, this, [this]() {
        m_etiquette_epinglee = -1;
        update();
    });

    setFixedHeight(hauteur_totale());
}

DockNavigation::~DockNavigation() = default;

// ---------------------------------------------------------------------------- reglages
void DockNavigation::set_taille_base(int px)
{
    m_taille_base = qMax(16, px);
    m_grossissement = qMax(m_grossissement, m_taille_base);
    m_hauteur_panneau = qMax(m_hauteur_panneau, m_taille_base);
    reconstruire_zones();
}

void DockNavigation::set_grossissement(int px)
{
    m_grossissement = qMax(m_taille_base, px);
    setFixedHeight(hauteur_totale());
    maj_geometrie_zones();
    demarrer_animation();
}

void DockNavigation::set_distance(int px)
{
    m_distance = qMax(1, px);
}

void DockNavigation::set_hauteur_panneau(int px)
{
    m_hauteur_panneau = qMax(m_taille_base, px);
    setFixedHeight(hauteur_totale());
    maj_geometrie_zones();
    demarrer_animation();
}

void DockNavigation::set_marge_bas(int px)
{
    m_marge_bas = qMax(0, px);
    setFixedHeight(hauteur_totale());
    maj_geometrie_zones();
    update();
}

void DockNavigation::set_ecart(int px)
{
    m_ecart = qMax(0, px);
    maj_geometrie_zones();
    update();
}

void DockNavigation::set_marge_interne(double px)
{
    m_marge_interne = qMax(0.0, px);
    updateGeometry();
    maj_geometrie_zones();
    update();
}

void DockNavigation::set_arrondi(double de_0_a_1)
{
    m_arrondi = qBound(0.0, de_0_a_1, 1.0);
    update();
}

void DockNavigation::set_ressort(const Dock::Ressort &ressort)
{
    m_ressort = ressort;
    m_ressort.masse = qMax(0.01, ressort.masse);
    m_ressort.raideur = qMax(1.0, ressort.raideur);
    m_ressort.amortissement = qMax(0.0, ressort.amortissement);
}

void DockNavigation::set_rebond(bool actif)
{
    m_rebond = actif;
}

void DockNavigation::set_etiquettes(bool actives)
{
    m_etiquettes = actives;
    setFixedHeight(hauteur_totale());
    update();
}

void DockNavigation::set_indicateurs(bool actifs)
{
    m_indicateurs = actifs;
    update();
}

void DockNavigation::set_pastilles(bool actives)
{
    m_pastilles = actives;
    update();
}

void DockNavigation::set_couleur_accent(const QColor &couleur)
{
    m_accent = couleur;
    update();
}

void DockNavigation::set_couleur_pastille(const QColor &couleur)
{
    m_couleur_pastille = couleur;
    update();
}

int DockNavigation::hauteur_totale() const
{
    const double marge = (m_hauteur_panneau - m_taille_base) / 2.0;
    // Ce qui depasse au-dessus du panneau quand un element est au plus grand...
    const double debordement = qMax(0.0, m_grossissement + marge - m_hauteur_panneau);
    // ... plus la hauteur du saut, qui part de la taille courante...
    const double saut = m_rebond ? m_grossissement * HOP : 0.0;
    // ... plus de quoi poser l'ombre du panneau (quatre halos de 4 px, pas plus).
    const double ombre = 7.0;
    // ... et de quoi loger l'etiquette au-dessus de la tuile la plus haute. Sans cette reserve,
    // la pastille serait rognee par le haut du widget des qu'une tuile monte (mesure : 36 px
    // necessaires, 25 px disponibles). Le dock passe de 121 a 132 px, pas plus.
    const double etiquette = m_etiquettes ? hauteur_etiquette() + ETIQUETTE_ECART_PX : 0.0;
    const double dessus = qMax(debordement + saut, etiquette);
    return static_cast<int>(m_marge_bas + m_hauteur_panneau + dessus + ombre);
}

double DockNavigation::hauteur_etiquette() const
{
    // La police est celle du reste de l'application : la taille « sous-titre » du projet
    // (Jetons::Typo::sous_titre, 15 px), en gras. Le 24 px de la retouche precedente etait un
    // titre de page dans une pastille de 40 px : lisible, mais hors du rythme typographique.
    QFont police = font();
    police.setPixelSize(Jetons::Typo::sous_titre);
    police.setWeight(QFont::Bold);
    return QFontMetrics(police).height() + 2 * ETIQUETTE_MARGE_V;
}

QString DockNavigation::etiquette_texte() const
{
    const int index = index_etiquette();
    if (index < 0) {
        return QString();
    }
    return m_elements.at(index).libelle;
}

bool DockNavigation::etiquette_visible() const
{
    return m_etiquettes && index_etiquette() >= 0;
}

int DockNavigation::index_etiquette() const
{
    // Le SURVOL passe avant l'epingle. C'est la demande du 07/12 : « des que je survole un
    // bouton, je dois voir le nom de CE bouton ». L'epingle ne sert que lorsque le pointeur est
    // ailleurs : elle garde l'etiquette du clic precedent pendant ses 1,6 s.
    const int index = (m_survole >= 0) ? m_survole : m_etiquette_epinglee;
    if (index < 0 || index >= m_elements.size() || m_elements.at(index).separateur) {
        return -1;
    }
    return index;
}

void DockNavigation::peindre_etiquette(QPainter &peintre)
{
    const int index = index_etiquette();
    if (index < 0) {
        return;
    }
    QFont police = font();
    police.setPixelSize(Jetons::Typo::sous_titre);
    police.setWeight(QFont::Bold);
    peintre.setFont(police);
    const QFontMetrics metriques(police);

    const QString texte = m_elements.at(index).libelle;
    const double largeur = metriques.horizontalAdvance(texte) + 2 * ETIQUETTE_MARGE_H;
    const double hauteur = hauteur_etiquette();

    // Au-dessus de la tuile, centree sur elle, et TOUJOURS dans le widget : une pastille rognee
    // serait pire que pas de pastille du tout.
    const QRectF tuile = rect_element(index, m_mouvements.at(index).taille,
                                      m_mouvements.at(index).montee);
    const double x = qBound(2.0, tuile.center().x() - largeur / 2.0,
                            qMax(2.0, double(width()) - largeur - 2));
    const double y = qMax(2.0, tuile.top() - hauteur - ETIQUETTE_ECART_PX);
    const QRectF cadre(x, y, largeur, hauteur);

    // Ombre douce, carte, liseré : les trois couches du composant d'origine.
    peintre.setPen(Qt::NoPen);
    for (int i = 3; i >= 1; --i) {
        peintre.setBrush(translucide(Theme::ombre(), 12 - i * 3));
        peintre.drawRoundedRect(cadre.adjusted(-i, -i + 2, i, i + 2), 7 + i, 7 + i);
    }
    peintre.setBrush(QColor(Theme::fondSurface()));
    peintre.setPen(QPen(QColor(Theme::bordure()), 1));
    peintre.drawRoundedRect(cadre, 8, 8);

    peintre.setPen(QColor(Theme::textePrincipal()));
    peintre.drawText(cadre, Qt::AlignCenter, texte);
}

double DockNavigation::taille_element(int index) const
{
    if (index < 0 || index >= int(m_mouvements.size())) {
        return 0.0;
    }
    return m_mouvements.at(index).taille;
}

// ---------------------------------------------------------------------------- elements
void DockNavigation::rafraichir_theme()
{
    m_accent = QColor(Theme::accent());
    m_couleur_pastille = QColor(Theme::alerte());
    update();
}

void DockNavigation::set_elements(const QVector<Dock::Element> &elements)
{
    m_elements = elements;
    reconstruire_zones();
}

int DockNavigation::nombre_elements() const
{
    return m_elements.size();
}

int DockNavigation::element_actif() const
{
    return m_actif;
}

bool DockNavigation::element_marque(int index) const
{
    // Le dessin, la recette et les tests passent tous par ici : il n'y a plus qu'une
    // definition de « cet element est allume ».
    return index >= 0 && index < m_elements.size() && index == m_actif;
}

QString DockNavigation::pastille(int index) const
{
    if (index < 0 || index >= m_elements.size())
    {
        return QString();
    }
    return m_elements.at(index).pastille;
}

void DockNavigation::set_element_actif(int index)
{
    m_actif = index;
    for (int i = 0; i < m_zones.size(); ++i) {
        m_zones.at(i)->setChecked(i == index);
    }
    update();
}

void DockNavigation::reconstruire_zones()
{
    // On efface les zones precedentes : le dock se reconstruit entierement, ce qui evite
    // qu'une zone survive a un element qui n'existe plus. Elles sont DETACHEES tout de suite
    // (setParent(nullptr)) et non seulement « deleteLater » : sans cela, une reconstruction
    // en rafale laisse une centaine de boutons invisibles dans l'arbre, et tout outil qui les
    // compte (le banc de mesure, la recette) voit double.
    for (QToolButton *zone : m_zones) {
        m_groupe->removeButton(zone);
        zone->hide();
        zone->setParent(nullptr);
        zone->deleteLater();
    }
    m_zones.clear();

    for (int i = 0; i < m_elements.size(); ++i) {
        auto *zone = new ZoneDock(this);
        zone->setText(m_elements.at(i).libelle);
        zone->setCheckable(!m_elements.at(i).separateur);
        zone->setChecked(i == m_actif);
        zone->setAccessibleName(m_elements.at(i).libelle);
        zone->setToolTip(m_elements.at(i).libelle);
        // La zone ne peint rien : son unique role est de porter les evenements. Elle porte le
        // nom d'objet « boutonDestination », celui que la recette et le pilote cherchent.
        zone->setAttribute(Qt::WA_Hover);
        // LE defaut du 07/12 : cette ligne etait ecrite `installEventFilter(zone)`, c'est-a-dire
        // « la zone filtre les evenements du dock » — l'inverse de ce qu'il faut. Le dock ne
        // recevait donc AUCUN Enter ni MouseMove de ses tuiles : ni etiquette au survol, ni
        // grossissement sous le pointeur. Seul le clic marchait, parce qu'il passe par le signal
        // `clicked`. Un test qui envoie un vrai QEvent::Enter l'a vu tout de suite.
        zone->installEventFilter(this);
        m_groupe->addButton(zone, i);
        m_zones.append(zone);
        connect(zone, &QToolButton::clicked, this, [this, i]() { clic_recu(i); });

        // LA ZONE DOIT ETRE MONTREE. Un enfant cree sur un parent DEJA visible ne nait pas
        // visible : sans ce show(), les zones reconstruites apres un rafraichissement de
        // pastille restent cachees — et une zone cachee ne recoit aucun evenement souris.
        // Mesure du 09/12 : apres l'enregistrement d'une operation (qui rafraichit la
        // pastille des budgets), le dock devenait MUET ; l'application ne repondait plus a
        // aucun clic sur ses destinations. Le premier passage, lui, se faisait avant
        // show() de la fenetre, d'ou l'illusion que tout allait bien.
        zone->show();
    }

    // reserve() explicite : sans lui, GCC 14 signale un faux positif dans qvector.h
    // (-Wstringop-overflow) a chaque agrandissement du tableau des mouvements, et le build
    // du produit doit rester a 0 avertissement.
    // std::vector et non QVector : GCC 14 signale un faux positif (-Wstringop-overflow dans
    // qvector.h) sur ce tableau-la, et le build du produit doit rester a 0 avertissement.
    Mouvement repos;
    repos.taille = m_taille_base;
    m_mouvements.assign(size_t(m_elements.size()), repos);

    setFixedHeight(hauteur_totale());
    maj_geometrie_zones();
    update();
}

void DockNavigation::maj_geometrie_zones()
{
    const double marge = (m_hauteur_panneau - m_taille_base) / 2.0;
    const int nombre = m_zones.size();
    if (nombre == 0) {
        return;
    }
    const double bas = rect_panneau().bottom() - marge;

    for (int i = 0; i < nombre; ++i) {
        const double largeur = largeur_element(i);
        // La zone reste a la taille de repos : c'est la tuile PEINTE qui grandit. La mise en
        // page ne bouge donc jamais sous le pointeur (regle du composant d'origine).
        m_zones.at(i)->setGeometry(qRound(x_element(i)), qRound(bas - m_taille_base),
                                   qMax(1, qRound(largeur)), m_taille_base);
    }
}

double DockNavigation::largeur_element(int index) const
{
    if (index < 0 || index >= m_elements.size()) {
        return m_taille_base;
    }
    return m_elements.at(index).separateur ? LARGEUR_SEPARATEUR : double(m_taille_base);
}

double DockNavigation::largeur_contenu() const
{
    const int nombre = m_elements.size();
    if (nombre == 0) {
        return 2 * m_marge_interne;
    }
    double total = 0.0;
    for (int i = 0; i < nombre; ++i) {
        total += largeur_element(i);
    }
    return total + (nombre - 1) * m_ecart + 2 * m_marge_interne;
}

double DockNavigation::x_element(int index) const
{
    const double depart = (width() - largeur_contenu()) / 2.0 + m_marge_interne;
    double x = depart;
    for (int i = 0; i < index; ++i) {
        x += largeur_element(i) + m_ecart;
    }
    return x;
}

// ---------------------------------------------------------------------------- dessin
QRectF DockNavigation::rect_panneau() const
{
    // Le panneau epouse ses elements et se centre : dans le composant d'origine, le dock est
    // un bloc de la largeur de son contenu, pas une barre qui traverse l'ecran.
    const double contenu = qMax(double(m_taille_base), largeur_contenu());
    const double x = (width() - contenu) / 2.0;
    return QRectF(x, height() - m_marge_bas - m_hauteur_panneau, contenu, m_hauteur_panneau);
}

QRectF DockNavigation::rect_element(int index, double taille, double montee) const
{
    const double marge = (m_hauteur_panneau - m_taille_base) / 2.0;
    const double centre = x_element(index) + largeur_element(index) / 2.0;
    const double bas = rect_panneau().bottom() - marge - montee;
    return QRectF(centre - taille / 2.0, bas - taille, taille, taille);
}

void DockNavigation::paintEvent(QPaintEvent *)
{
    QPainter peintre(this);
    peintre.setRenderHint(QPainter::Antialiasing);
    peintre.setRenderHint(QPainter::SmoothPixmapTransform);
    peintre.setRenderHint(QPainter::TextAntialiasing);

    const double marge = (m_hauteur_panneau - m_taille_base) / 2.0;
    const QRectF panneau = rect_panneau();
    const double rayon_panneau = m_taille_base * m_arrondi * 0.5 + marge;

    // --- L'ombre du panneau : quatre halos de plus en plus larges et de plus en plus clairs.
    // (Le composant web la confie a un box-shadow ; en Qt elle se dessine.)
    peintre.setPen(Qt::NoPen);
    for (int i = 4; i >= 1; --i) {
        peintre.setBrush(translucide(Theme::ombre(), 8 - i));
        peintre.drawRoundedRect(panneau.adjusted(-i, -i + 2, i, i + 4),
                                rayon_panneau + i, rayon_panneau + i);
    }

    // --- Le panneau de verre : --dock-panel du theme clair, rgba(240,240,243,0.8).
    QColor fond(Theme::fondSurface());
    fond.setAlpha(204);
    peintre.setBrush(fond);
    peintre.setPen(QPen(translucide(Theme::ombre(), 18), 1));
    peintre.drawRoundedRect(panneau.adjusted(0.5, 0.5, -0.5, -0.5), rayon_panneau, rayon_panneau);
    // Le liseré clair du haut, qui donne l'effet de verre.
    peintre.setPen(QPen(translucide(Theme::reflet(), 230), 1));
    peintre.drawLine(QPointF(panneau.left() + rayon_panneau, panneau.top() + 1.5),
                     QPointF(panneau.right() - rayon_panneau, panneau.top() + 1.5));

    // --- Les elements.
    for (int i = 0; i < m_elements.size(); ++i) {
        const Dock::Element &element = m_elements.at(i);
        const Mouvement &mouvement = m_mouvements.at(i);

        if (element.separateur) {
            // Un trait franc, pas un fil : 1,5 px de large, la moitie de la hauteur de la tuile,
            // et la meme couleur que les bordures des tuiles. Mesure du 07/12 : a 1 px et
            // alpha 31, il ne se voyait pas du tout dans une capture.
            const double hauteur = m_taille_base * 0.54;
            const QRectF fente = rect_element(i, 1, 0);
            const double x = fente.center().x();
            const double centre_y = rect_panneau().center().y();
            peintre.setPen(QPen(translucide(Theme::ombre(), 56), 1.5, Qt::SolidLine, Qt::RoundCap));
            peintre.drawLine(QPointF(x, centre_y - hauteur / 2), QPointF(x, centre_y + hauteur / 2));
            continue;
        }

        const QRectF tuile = rect_element(i, mouvement.taille, mouvement.montee);
        const bool survole = (m_survole == i);
        // Une seule source (correctif 11) : `m_actif`, et rien que lui. Voir dock.h.
        const bool actif = element_marque(i);
        const QRectF ombre_tuile = tuile.translated(0, 2);
        const double rayon_tuile = qMax(4.0, tuile.width() * m_arrondi * 0.5);

        // L'ombre de la tuile (0 4px 10px -4px rgba(24,24,27,0.25)).
        peintre.setPen(Qt::NoPen);
        peintre.setBrush(translucide(Theme::ombre(), 22));
        peintre.drawRoundedRect(ombre_tuile.adjusted(-1, -1, 1, 3), rayon_tuile + 1,
                                rayon_tuile + 1);

        // La tuile : degrade blanc -> #f6f6f8, liseré et reflet du haut.
        QLinearGradient degrade(tuile.topLeft(), tuile.bottomLeft());
        degrade.setColorAt(0.0, QColor(Theme::tuileHaut()));
        degrade.setColorAt(1.0, QColor(Theme::tuileBas()));
        peintre.setBrush(degrade);
        peintre.setPen(QPen(translucide(Theme::ombre(), 20), 1));
        peintre.drawRoundedRect(tuile.adjusted(0.5, 0.5, -0.5, -0.5), rayon_tuile, rayon_tuile);
        peintre.setPen(QPen(QColor(Theme::reflet()), 1));
        peintre.drawLine(QPointF(tuile.left() + rayon_tuile, tuile.top() + 1.5),
                         QPointF(tuile.right() - rayon_tuile, tuile.top() + 1.5));

        // L'icone : 50 % de la tuile (44 % dans le composant d'origine). Nos pictogrammes sont
        // des traits de 1,7 px, pas des illustrations pleines : a 44 % ils se lisent mal.
        const int cote = qMax(8, qRound(tuile.width() * RATIO_ICONE));
        QIcon::Mode mode = QIcon::Normal;
        QIcon::State etat = actif ? QIcon::On : QIcon::Off;
        if (!actif && survole) {
            mode = QIcon::Active;
        }
        const QPixmap image = element.icone.pixmap(QSize(cote, cote), mode, etat);
        const QRect cible(qRound(tuile.center().x() - cote / 2.0),
                          qRound(tuile.center().y() - cote / 2.0), cote, cote);
        peintre.drawPixmap(cible, image);

        // L'anneau de focus : critere 6 du chantier, et l'accent du composant d'origine.
        // Dessine UNIQUEMENT si le focus vient du clavier : au demarrage, Qt donne le focus a
        // la premiere case sans que personne n'ait touche au clavier ; un anneau bleu sur
        // « Comptes » ferait croire que c'est la page affichee.
        if (m_focus_clavier && i < m_zones.size() && m_zones.at(i)->hasFocus()) {
            peintre.setBrush(Qt::NoBrush);
            peintre.setPen(QPen(m_accent, Jetons::Focus::anneau));
            const double d = Jetons::Focus::decalage;
            peintre.drawRoundedRect(tuile.adjusted(-d, -d, d, d), rayon_tuile + d, rayon_tuile + d);
        }

        // La pastille de notification : un nombre, ou un simple point.
        // Mesure du 07/12 : a 38 % de la tuile elle se perdait ; elle passe a 46 %, avec un
        // cerne de la couleur du panneau qui la detache de l'icone (procédé de la reference).
        if (m_pastilles && !element.pastille.isEmpty()) {
            const bool point = element.pastille_point;
            const double h = tuile.width() * (point ? 0.26 : 0.46);
            const double largeur = point ? h : qMax(h, h * 1.25);
            const double cy = tuile.top() + h * 0.45;
            const double cx = tuile.right() - largeur * 0.45;
            const QRectF pastille(cx - largeur / 2.0, cy - h / 2.0, largeur, h);

            QColor cerne(Theme::fondSurface());
            cerne.setAlpha(242);
            peintre.setPen(Qt::NoPen);
            peintre.setBrush(cerne);
            peintre.drawRoundedRect(pastille.adjusted(-3, -3, 3, 3), (h + 6) / 2, (h + 6) / 2);

            peintre.setBrush(m_couleur_pastille);
            peintre.drawRoundedRect(pastille, h / 2, h / 2);
            if (!point) {
                peintre.setPen(QColor(Theme::texteSurFondPlein()));
                QFont police = font();
                police.setPixelSize(qMax(8, qRound(h * 0.62)));
                police.setWeight(QFont::Bold);
                peintre.setFont(police);
                peintre.drawText(pastille, Qt::AlignCenter, element.pastille);
            }
        }

        // Le point de l'element actif (--dock-dot, sous l'element, dans la marge du panneau).
        if (m_indicateurs && actif) {
            peintre.setPen(Qt::NoPen);
            QColor teinte = m_accent;
            teinte.setAlpha(200);
            peintre.setBrush(teinte);
            const double cote_point = 4.0;
            peintre.drawEllipse(QPointF(tuile.center().x(),
                                        rect_panneau().bottom() - marge / 2.0 - cote_point / 2.0),
                                cote_point / 2.0, cote_point / 2.0);
        }
    }
    // --- L'etiquette de survol, peinte en dernier : elle doit passer par-dessus tout.
    peindre_etiquette(peintre);
}

// ---------------------------------------------------------------------------- animation
void DockNavigation::cibles(double *cible, double *centre_repos) const
{
    const double marge = (m_hauteur_panneau - m_taille_base) / 2.0;
    const int nombre = m_elements.size();
    const double total = nombre * m_taille_base + (nombre - 1) * m_ecart + 2 * marge;
    const double depart = (width() - total) / 2.0;

    // La position du « pointeur » : la souris si elle est dans le dock, sinon l'element qui a
    // le focus. Sans cela, le clavier ne ferait rien grossir du tout.
    double pointeur = m_pointeur_x;
    bool actif = m_pointeur_dedans;
    if (!actif && m_survole >= 0 && m_survole < nombre) {
        // Une case se sait survolee : on s'en sert meme si Qt a envoye un Leave de trop
        // (arrive avec les evenements synthetiques du banc de mesure).
        pointeur = depart + m_survole * (m_taille_base + m_ecart) + m_taille_base / 2.0;
        actif = true;
    }
    if (!actif && m_focus_clavier) {
        for (int i = 0; i < m_zones.size(); ++i) {
            if (m_zones.at(i)->hasFocus()) {
                pointeur = depart + i * (m_taille_base + m_ecart) + m_taille_base / 2.0;
                actif = true;
            }
        }
    }

    for (int i = 0; i < nombre; ++i) {
        centre_repos[i] = depart + i * (m_taille_base + m_ecart) + m_taille_base / 2.0;
        if (!actif) {
            cible[i] = m_taille_base;
            continue;
        }
        const double distance = qAbs(pointeur - centre_repos[i]);
        const double portee = qMin(1.0, distance / double(m_distance));
        // cos^2 : la courbe du composant d'origine, qui donne un ventre doux autour du pointeur.
        const double ventre = qCos(portee * M_PI / 2.0);
        cible[i] = m_taille_base + (m_grossissement - m_taille_base) * ventre * ventre;
    }
}

void DockNavigation::demarrer_animation()
{
    if (!m_minuteur->isActive()) {
        m_chrono.start();
        m_minuteur->start();
    }
}

void DockNavigation::avancer()
{
    const double dt = qBound(0.001, m_chrono.restart() / 1000.0, 1.0 / 30.0);

    // Deux tableaux de travail, a taille fixe : un QVector temporaire ici declenchait un
    // faux positif de GCC 14 (-Wstringop-overflow dans qvector.h), et le build doit rester
    // a 0 avertissement.
    QVarLengthArray<double, 16> cible(m_elements.size());
    QVarLengthArray<double, 16> repos(m_elements.size());
    for (int i = 0; i < m_elements.size(); ++i) {
        cible[i] = m_taille_base;
        repos[i] = 0.0;
    }
    cibles(cible.data(), repos.data());

    const double k = m_ressort.raideur / m_ressort.masse;
    const double c = m_ressort.amortissement / m_ressort.masse;
    const int pas = qMax(1, int(dt * 240));
    const double h = dt / pas;

    bool ca_bouge = false;
    for (int i = 0; i < int(m_mouvements.size()); ++i) {
        Mouvement &mouvement = m_mouvements[size_t(i)];
        if (m_elements.at(i).separateur) {
            continue;
        }

        for (int p = 0; p < pas; ++p) {
            // Le ressort du composant d'origine, integre tel quel (forme stable, sous-pas).
            mouvement.vitesse =
                (mouvement.vitesse + h * k * (cible.at(i) - mouvement.taille)) /
                (1.0 + h * c + h * h * k);
            mouvement.taille += mouvement.vitesse * h;

            if (mouvement.saute) {
                mouvement.elan -= mouvement.gravite * h;
                mouvement.montee += mouvement.elan * h;
                if (mouvement.montee <= 0.0) {
                    mouvement.montee = 0.0;
                    mouvement.elan *= -REBOND;
                    if (mouvement.elan < 1.0) {
                        mouvement.elan = 0.0;
                        mouvement.saute = false;
                    }
                }
            }
        }

        if (qAbs(mouvement.vitesse) < REPOS && qAbs(cible.at(i) - mouvement.taille) < REPOS) {
            mouvement.taille = cible.at(i);
            mouvement.vitesse = 0.0;
        } else {
            ca_bouge = true;
        }
        if (mouvement.saute) {
            ca_bouge = true;
        }
    }

    update();

    if (!ca_bouge) {
        m_minuteur->stop();
    }
}

void DockNavigation::sauter(int index)
{
    if (!m_rebond || index < 0 || index >= int(m_mouvements.size())) {
        return;
    }
    Mouvement &mouvement = m_mouvements[size_t(index)];
    if (mouvement.saute) {
        return;
    }
    // Meme calcul que le composant d'origine : gravite deduite de la hauteur et de la duree.
    const double hauteur = mouvement.taille * HOP;
    mouvement.gravite = (8.0 * hauteur) / (HOP_TIME * HOP_TIME);
    mouvement.elan = (mouvement.gravite * HOP_TIME) / 2.0;
    mouvement.montee = 0.0;
    mouvement.saute = true;
    demarrer_animation();
}

void DockNavigation::clic_recu(int index)
{
    if (index < 0 || index >= m_elements.size() || m_elements.at(index).separateur) {
        return;
    }
    sauter(index);
    montrer_etiquette_bref(index, 1600);
    emit element_active(index);
}

void DockNavigation::montrer_etiquette_bref(int index, int duree_ms)
{
    if (!m_etiquettes || index < 0 || index >= m_elements.size()) {
        return;
    }
    m_etiquette_epinglee = index;
    m_minuteur_etiquette->start(duree_ms);
    update();
}

void DockNavigation::survoler(int index)
{
    if (index < 0 || index >= m_elements.size()) {
        m_survole = -1;
        m_pointeur_dedans = false;
        update();
        demarrer_animation();
        return;
    }
    const double marge = (m_hauteur_panneau - m_taille_base) / 2.0;
    const int nombre = m_elements.size();
    const double total = nombre * m_taille_base + (nombre - 1) * m_ecart + 2 * marge;
    const double depart = (width() - total) / 2.0;
    m_survole = index;
    m_pointeur_dedans = true;
    m_pointeur_x = depart + index * (m_taille_base + m_ecart) + m_taille_base / 2.0;
    emit survol_change(index);
    update();
    demarrer_animation();
}

// ---------------------------------------------------------------------------- menu
void DockNavigation::ouvrir_menu(int index, const QPoint &position_globale)
{
    if (index < 0 || index >= m_elements.size()) {
        return;
    }
    const QVector<Dock::LigneMenu> lignes = m_elements.at(index).menu;
    if (lignes.isEmpty()) {
        return;
    }

    QMenu menu(this);
    menu.setObjectName(QStringLiteral("menuDock"));
    // Construction recursive : une ligne est un trait, un choix, ou un sous-menu.
    std::function<void(QMenu *, const QVector<Dock::LigneMenu> &)> remplir;
    remplir = [&remplir](QMenu *cible, const QVector<Dock::LigneMenu> &liste) {
        for (const Dock::LigneMenu &ligne : liste) {
            if (ligne.separateur) {
                cible->addSeparator();
                continue;
            }
            if (!ligne.sous_menu.isEmpty()) {
                QMenu *sous = cible->addMenu(ligne.libelle);
                remplir(sous, ligne.sous_menu);
                continue;
            }
            QAction *action = cible->addAction(ligne.libelle);
            action->setEnabled(ligne.actif);
            if (!ligne.raccourci.isEmpty()) {
                action->setShortcut(QKeySequence(ligne.raccourci));
            }
            if (ligne.coche_visible) {
                action->setCheckable(true);
                action->setChecked(ligne.coche);
            }
            const std::function<void()> geste = ligne.geste;
            if (geste) {
                QObject::connect(action, &QAction::triggered, cible, [geste]() { geste(); });
            }
        }
    };
    remplir(&menu, lignes);
    menu.exec(position_globale);
}

// ---------------------------------------------------------------------------- evenements
void DockNavigation::resizeEvent(QResizeEvent *evenement)
{
    QWidget::resizeEvent(evenement);
    maj_geometrie_zones();
}

void DockNavigation::leaveEvent(QEvent *evenement)
{
    QWidget::leaveEvent(evenement);
    m_pointeur_dedans = false;
    if (m_survole != -1) {
        m_survole = -1;
        emit survol_change(-1);
    }
    // L'etiquette s'efface avec le survol, sauf si un clic vient de l'epingler : elle a encore
    // 1,6 s a vivre.
    update();
    demarrer_animation();
}

void DockNavigation::mouseMoveEvent(QMouseEvent *evenement)
{
    m_pointeur_dedans = true;
    m_pointeur_x = evenement->pos().x();
    demarrer_animation();
    QWidget::mouseMoveEvent(evenement);
}

bool DockNavigation::eventFilter(QObject *objet, QEvent *evenement)
{
    auto *zone = qobject_cast<QToolButton *>(objet);
    if (zone == nullptr) {
        return QWidget::eventFilter(objet, evenement);
    }
    const int index = m_zones.indexOf(zone);

    switch (evenement->type()) {
    case QEvent::MouseMove: {
        auto *souris = static_cast<QMouseEvent *>(evenement);
        m_pointeur_dedans = true;
        m_pointeur_x = zone->mapTo(this, souris->pos()).x();
        if (m_survole != index) {
            m_survole = index;
            emit survol_change(index);
            update();
        }
        demarrer_animation();
        break;
    }
    case QEvent::Enter:
        m_pointeur_dedans = true;
        m_survole = index;
        update();
        demarrer_animation();
        break;
    case QEvent::Leave:
        // Passer d'une case a une autre ne doit pas faire clignoter l'etiquette : c'est
        // DockNavigation::leaveEvent() qui la retire, quand le pointeur quitte vraiment le dock.
        break;
    case QEvent::FocusIn: {
        auto *focus = static_cast<QFocusEvent *>(evenement);
        m_focus_clavier = (focus->reason() != Qt::MouseFocusReason
                           && focus->reason() != Qt::ActiveWindowFocusReason);
        demarrer_animation();
        update();
        break;
    }
    case QEvent::FocusOut:
        update();
        break;
    case QEvent::KeyPress: {
        auto *touche = static_cast<QKeyEvent *>(evenement);
        const int nombre = m_zones.size();
        int cible = -1;
        switch (touche->key()) {
        case Qt::Key_Left:
            cible = (index <= 0) ? nombre - 1 : index - 1;
            break;
        case Qt::Key_Right:
            cible = (index < 0 || index == nombre - 1) ? 0 : index + 1;
            break;
        case Qt::Key_Home:
            cible = 0;
            break;
        case Qt::Key_End:
            cible = nombre - 1;
            break;
        case Qt::Key_Menu:
            ouvrir_menu(index, zone->mapToGlobal(zone->rect().center()));
            return true;
        default:
            if (touche->key() == Qt::Key_F10 && (touche->modifiers() & Qt::ShiftModifier)) {
                ouvrir_menu(index, zone->mapToGlobal(zone->rect().center()));
                return true;
            }
            return QWidget::eventFilter(objet, evenement);
        }
        if (cible >= 0 && cible < nombre) {
            m_zones.at(cible)->setFocus(Qt::ShortcutFocusReason);
            return true;
        }
        break;
    }
    case QEvent::ContextMenu: {
        auto *contexte = static_cast<QContextMenuEvent *>(evenement);
        ouvrir_menu(index, contexte->globalPos());
        return true;
    }
    default:
        break;
    }
    return QWidget::eventFilter(objet, evenement);
}
