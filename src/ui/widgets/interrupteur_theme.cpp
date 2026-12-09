// ----------------------------------------------------------------------------
// interrupteur_theme.cpp
// Rôle    : la peinture et l'animation de l'interrupteur clair / sombre.
// Module  : UI / widgets (M8-U)   Auteur : Stane   Date : 10/12/2026
//
// From Uiverse.io by JkHuger - https://uiverse.io/JkHuger/itchy-turtle-45
// MIT License, Copyright (c) JkHuger (JkHuger)
//
// Le CSS d'origine, recopié ici pour qu'on puisse suivre la transposition sans quitter le
// fichier (les valeurs sont celles du composant, pas des réglages à moi) :
//
//   .switch                130 x 50, border-radius 25, background rgb(4,52,73),
//                          overflow: hidden, transition sur background-image
//   .switch:checked        background rgb(0,195,255)
//   .switch:after          pastille 46 x 46, #fff, left/top 2, animation .7s
//                          cubic-bezier(.8,.5,.2,1.4) ; 0 % translateX(80/0), 50 % width 75
//                          et radius 25 ; ombre intérieure ±5px -5px 4px rgba(53,53,53,.3)
//   .switch:before         astre 15 x 15 à left 15 / top 5, transform-origin 53px 10px ;
//                          soleil : #f5daaa, halo 10/20/30 px #f5deb4, liseré #efd3a3,
//                          blur(1px) ; lune : fond transparent + box-shadow 5px -1px 0 #fff
//   @keyframes moon/sun    rotation 0 <-> 170°, astre échangé entre 90 % et 100 %
//
// DEUX COMPORTEMENTS DU CSS QUI SE VOIENT ET QU'ON A REPRODUITS
//   1. La piste ne se FOND pas : la transition porte sur `background-image`, pas sur
//      `background-color`. Mesure sur le composant d'origine : à 100 ms, la piste est déjà
//      entièrement cyan (0,195,255). On change donc la teinte d'un coup, au départ.
//   2. La pastille est rognée par la piste (`overflow: hidden`) quand la courbe la fait
//      dépasser : le rebond de cubic-bezier(x, 1.4) se voit comme un écrasement contre le
//      bord arrondi, pas comme une sortie de la piste.
// ----------------------------------------------------------------------------
#include "ui/widgets/interrupteur_theme.h"

#include <QColor>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QRadialGradient>

#include "ui/theme.h"

namespace
{
// Position de l'astre dans la piste, et point fixe de sa rotation, en pixels du composant :
// left 15 / top 5 et transform-origin 53px 10px — cette origine est RELATIVE à la boîte de
// l'astre, comme le veut le CSS ; le pivot tombe donc à (68, 15) dans la piste.
constexpr qreal ASTRE_GAUCHE = 15.0;
constexpr qreal ASTRE_HAUT = 5.0;
constexpr qreal ASTRE_ORIGINE_X = 53.0;
constexpr qreal ASTRE_ORIGINE_Y = 10.0;
// Décalage du disque blanc qui dessine le croissant : box-shadow: 5px -1px 0 #fff.
constexpr qreal LUNE_DECALAGE_X = 5.0;
constexpr qreal LUNE_DECALAGE_Y = -1.0;
constexpr qreal ROTATION_MAX = 170.0;

// Le profil du halo du soleil, mesuré sur le composant d'origine (image de référence
// rendue par un navigateur, voir PREUVES/). À chaque distance r du centre, en pixels, on a
// relevé l'opacité de la teinte #f5daaa par-dessus la piste cyan : 1 jusqu'à 4,5 px, puis
// une décroissance continue jusqu'à ≈ 0 à 26 px. Un seul dégradé radial suffit à retrouver
// l'image de référence (écart moyen < 2 niveaux sur 255, voir RAPPORT_VALIDATION.md).
struct PointHalo
{
    qreal distance;
    qreal opacite;
};
const PointHalo PROFIL_HALO[] = {
    { 0.0, 1.000 },  { 4.5, 1.000 },  { 5.5, 0.981 },  { 6.5, 0.902 },
    { 7.5, 0.732 },  { 8.5, 0.554 },  { 9.5, 0.443 },  { 10.5, 0.383 },
    { 12.0, 0.310 }, { 13.0, 0.269 }, { 15.0, 0.200 }, { 17.0, 0.147 },
    { 19.0, 0.112 }, { 21.0, 0.085 }, { 23.0, 0.063 }, { 26.0, 0.030 }
};
constexpr qreal RAYON_HALO = 26.0;

// Une teinte de la palette, avec l'opacité voulue. Aucune couleur n'est écrite ici : elles
// viennent toutes de Theme::interrupteur() (règle RT-02, et le test le vérifie).
QColor teinte(const QString &valeur, qreal opacite)
{
    QColor couleur(valeur);
    couleur.setAlphaF(qBound(0.0, opacite, 1.0));
    return couleur;
}
} // namespace

InterrupteurTheme::InterrupteurTheme(QWidget *parent)
    : QAbstractButton(parent)
    , m_animation(new QPropertyAnimation(this, "avancement", this))
{
    setObjectName(QStringLiteral("interrupteurTheme"));
    setCheckable(false);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    // La taille du composant, au pixel : tout le reste s'en déduit.
    setFixedSize(LARGEUR, HAUTEUR);

    // Le clic (et Espace, qu'un QAbstractButton transforme en clic) EST le geste : le
    // widget se suffit a lui-meme, l'appelant n'a que `mode_demande` a ecouter.
    connect(this, &QAbstractButton::clicked, this, &InterrupteurTheme::basculer);

    m_animation->setDuration(DUREE_MS);
    m_animation->setStartValue(0.0);
    m_animation->setEndValue(1.0);
    // Linéaire : les trois courbes du CSS (glissade, étirement, rotation) sont appliquées
    // dans la peinture, chacune sur son intervalle. Une seule courbe ici fausserait les
    // deux autres.
    m_animation->setEasingCurve(QEasingCurve::Linear);
    connect(m_animation, &QPropertyAnimation::finished, this, [this]() {
        m_anime = false;
        m_avancement = 1.0;
        update();
    });

    m_sombre = (Theme::mode_courant() == Theme::Mode::Sombre);
    rafraichir_bulle();
}

QSize InterrupteurTheme::sizeHint() const
{
    return QSize(LARGEUR, HAUTEUR);
}

QSize InterrupteurTheme::minimumSizeHint() const
{
    return QSize(LARGEUR, HAUTEUR);
}

bool InterrupteurTheme::est_sombre() const
{
    return m_sombre;
}

qreal InterrupteurTheme::avancement() const
{
    return m_avancement;
}

void InterrupteurTheme::set_avancement(qreal valeur)
{
    m_avancement = qBound(0.0, valeur, 1.0);
    update();
}

void InterrupteurTheme::set_sombre(bool sombre)
{
    // Déjà dans cet état : on ne touche à rien. C'est ce qui protège l'animation en cours —
    // l'interrupteur annonce le mode, la fenêtre applique le thème, `theme_change` revient
    // ici, et cette sortie évite de couper le geste de l'utilisateur au premier millième.
    if (sombre == m_sombre) {
        return;
    }
    m_sombre = sombre;
    m_animation->stop();
    m_anime = false;
    m_avancement = 1.0;
    rafraichir_bulle();
    update();
}

void InterrupteurTheme::basculer()
{
    // On inverse l'état, puis on anime DEPUIS zéro : les images-clés du CSS décrivent le
    // trajet entier, pas une reprise au milieu. Un clic pendant l'animation repart donc de
    // la position d'arrivée de la cible précédente, exactement comme le navigateur.
    m_sombre = !m_sombre;
    m_anime = true;
    m_avancement = 0.0;
    m_animation->stop();
    m_animation->start();
    rafraichir_bulle();
    update();

    // Le composant ne décide de rien : il dit ce que l'utilisateur veut, et la fenêtre
    // l'applique (et l'enregistre) par un seul chemin, le même que le menu.
    emit mode_demande(m_sombre);
}

void InterrupteurTheme::rafraichir_bulle()
{
    // Un interrupteur sans légende doit au moins se nommer : au clavier, c'est ce texte que
    // le lecteur d'écran lit, et l'infobulle dit ce que le geste VA faire.
    setAccessibleName(tr("Thème clair ou sombre"));
    setAccessibleDescription(m_sombre ? tr("Thème sombre activé") : tr("Thème clair activé"));
    setToolTip(m_sombre ? tr("Passer en thème clair") : tr("Passer en thème sombre"));
}

qreal InterrupteurTheme::bezier(qreal avancement, qreal x1, qreal y1, qreal x2, qreal y2)
{
    // cubic-bezier(x1, y1, x2, y2) : on cherche t tel que x(t) = avancement (Newton), puis
    // on lit y(t). y peut sortir de [0,1] : c'est là que naît le rebond du composant.
    const qreal x = qBound(0.0, avancement, 1.0);
    if (x <= 0.0) {
        return 0.0;
    }
    if (x >= 1.0) {
        return 1.0;
    }

    qreal t = x;
    for (int essai = 0; essai < 8; ++essai) {
        const qreal inverse = 1.0 - t;
        const qreal courant = 3.0 * inverse * inverse * t * x1 + 3.0 * inverse * t * t * x2
                              + t * t * t;
        const qreal erreur = courant - x;
        if (qAbs(erreur) < 1.0e-6) {
            break;
        }
        const qreal pente = 3.0 * inverse * inverse * x1 + 6.0 * inverse * t * (x2 - x1)
                            + 3.0 * t * t * (1.0 - x2);
        if (qAbs(pente) < 1.0e-6) {
            break;
        }
        t = qBound(0.0, t - erreur / pente, 1.0);
    }

    const qreal inverse = 1.0 - t;
    return 3.0 * inverse * inverse * t * y1 + 3.0 * inverse * t * t * y2 + t * t * t;
}

qreal InterrupteurTheme::largeur_pastille(qreal u)
{
    if (u <= 0.0 || u >= 1.0) {
        return PASTILLE;
    }
    // Deux images-clés (0 % -> 50 % -> 100 %) : la largeur monte de 46 à 75 puis REDESCEND
    // à 46, chacune des deux moitiés étant animée par la même courbe. La seconde moitié
    // part de 75 (et non de 46) : l'écrire comme une simple remontée donnerait une pastille
    // trop large sur la fin du trajet (mesuré : +5 px à 650 ms sur l'image de référence).
    const qreal moitie = (u < 0.5) ? (u * 2.0) : ((u - 0.5) * 2.0);
    const qreal part = bezier(moitie, 0.8, 0.5, 0.2, 1.4);
    return (u < 0.5) ? (PASTILLE + (ETIREMENT - PASTILLE) * part)
                     : (ETIREMENT - (ETIREMENT - PASTILLE) * part);
}

qreal InterrupteurTheme::solarite(qreal u)
{
    // Les images-clés du CSS changent d'astre entre 50 % et 90 % de l'animation seulement :
    // avant 50 % l'astre tourne encore sous sa forme de départ, après 90 % il est arrivé.
    // Entre les deux, le croissant devient soleil (ou l'inverse) par fondu — c'est ce qui
    // donne l'impression que l'astre se métamorphose en fin de course.
    if (u <= 0.5) {
        return 0.0;
    }
    if (u >= 0.9) {
        return 1.0;
    }
    const qreal local = (u - 0.5) / 0.4;
    return bezier(local, 0.25, 0.1, 0.25, 1.0);
}

void InterrupteurTheme::paintEvent(QPaintEvent *)
{
    const Theme::TeintesInterrupteur &t = Theme::interrupteur();
    QPainter pinceau(this);
    pinceau.setRenderHint(QPainter::Antialiasing, true);
    pinceau.setRenderHint(QPainter::TextAntialiasing, true);

    const qreal u = m_avancement;
    // L'état visé pilote toute la peinture : pendant l'animation, c'est la cible, et au
    // repos c'est l'état courant. Une seule source de vérité (leçon du dock, correctif 11).
    const bool sombre = m_sombre;

    // --- La piste (overflow: hidden) --------------------------------------
    const QRectF piste(0.0, 0.0, LARGEUR, HAUTEUR);
    QPainterPath chemin_piste;
    chemin_piste.addRoundedRect(piste, RAYON, RAYON);
    pinceau.setClipPath(chemin_piste);
    pinceau.fillPath(chemin_piste,
                     QColor(sombre ? t.glissiere_sombre : t.glissiere_claire));

    // --- L'astre, PEINT AVANT la pastille ---------------------------------
    // Dans le CSS, ::before (l'astre) passe sous ::after (la pastille) : en mode sombre, la
    // lune disparaît donc derrière la pastille quand celle-ci est à gauche.
    const qreal douceur = bezier(u, 0.25, 0.1, 0.25, 1.0);   // ease, sur toute la durée
    const qreal part_soleil = sombre ? (1.0 - solarite(u)) : solarite(u);
    const qreal angle = ROTATION_MAX * (sombre ? douceur : (1.0 - douceur));

    if (part_soleil > 0.002 || part_soleil < 0.998) {
        pinceau.save();
        // Rotation autour de l'origine du CSS, exprimée dans le repère de la piste.
        const QPointF pivot(ASTRE_GAUCHE + ASTRE_ORIGINE_X, ASTRE_HAUT + ASTRE_ORIGINE_Y);
        pinceau.translate(pivot);
        pinceau.rotate(angle);
        pinceau.translate(-pivot);

        const QPointF centre(ASTRE_GAUCHE + ASTRE / 2.0, ASTRE_HAUT + ASTRE / 2.0);
        const qreal rayon = ASTRE / 2.0;

        // La lune : un disque blanc décalé, MOINS le disque de l'élément lui-même. Le CSS
        // obtient ce croissant parce qu'une ombre portée n'est jamais peinte sous sa propre
        // boîte ; ici, on soustrait le disque, ce qui donne exactement la même forme.
        if (part_soleil < 0.998) {
            QPainterPath disque;
            disque.addEllipse(centre + QPointF(LUNE_DECALAGE_X, LUNE_DECALAGE_Y), rayon, rayon);
            QPainterPath trou;
            trou.addEllipse(centre, rayon, rayon);
            pinceau.setPen(Qt::NoPen);
            pinceau.setBrush(teinte(t.lune, 1.0 - part_soleil));
            pinceau.drawPath(disque.subtracted(trou));
        }

        // Le soleil : un disque #f5daaa et son halo #f5deb4 (10, 20 et 30 px de flou dans le
        // CSS), rendus par le profil mesuré sur l'image de référence.
        if (part_soleil > 0.002) {
            QRadialGradient halo(centre, RAYON_HALO);
            for (const PointHalo &point : PROFIL_HALO) {
                halo.setColorAt(point.distance / RAYON_HALO,
                                teinte(t.soleil, point.opacite * part_soleil));
            }
            pinceau.setPen(Qt::NoPen);
            pinceau.setBrush(halo);
            pinceau.drawEllipse(centre, RAYON_HALO, RAYON_HALO);
        }
        pinceau.restore();
    }

    // --- La pastille ------------------------------------------------------
    // translateX : 0 -> 80 px, courbe cubic-bezier(.8,.5,.2,1.4), qui dépasse 1 (rebond).
    const qreal glisse = bezier(u, 0.8, 0.5, 0.2, 1.4);
    // Position 0 = à gauche (sombre), 1 = à droite (clair).
    const qreal position = sombre ? (1.0 - glisse) : glisse;

    const qreal largeur = largeur_pastille(u);
    const qreal gauche = MARGE + COURSE * position;
    const QRectF pastille(gauche, MARGE, largeur, PASTILLE);
    // border-radius 50 % au repos (23 px), 25 px à mi-course : deux rayons distincts, comme
    // le composant, donc un galet et non un ovale.
    const qreal rayon_x = qMin(qreal(RAYON), largeur / 2.0);
    const qreal rayon_y = PASTILLE / 2.0;

    QPainterPath chemin_pastille;
    chemin_pastille.addRoundedRect(pastille, rayon_x, rayon_y);
    pinceau.fillPath(chemin_pastille, QColor(t.pastille));

    // L'ombre intérieure de la pastille (inset ±5px -5px 4px rgba(53,53,53,.3)) : la bille
    // est éclairée du côté du bord de la piste où elle se trouve, donc assombrie de l'autre
    // et par en dessous. Rendue par un dégradé radial centré sur le point décalé, dont la
    // montée a été calée sur l'image de référence (profil relevé à 0, 3, 6 et 9 px du bord).
    pinceau.save();
    pinceau.setClipPath(chemin_pastille);
    const qreal cote = sombre ? 1.0 : -1.0;
    const QPointF centre_ombre = pastille.center() + QPointF(5.0 * cote, -5.0);
    QRadialGradient ombre(centre_ombre, qMax(largeur, qreal(PASTILLE)) * 0.72);
    QColor bord = QColor(t.ombre_pastille);
    QColor milieu = bord;
    milieu.setAlpha(0);
    // Rayon 33 px : la montée mesurée va de 20,2 px (opacité nulle) à 25,5 px (opacité
    // 0,30), soit 0,612 et 0,773 du rayon. C'est ce qui redonne le liseré sombre du CSS.
    ombre.setColorAt(0.0, milieu);
    ombre.setColorAt(0.612, milieu);
    ombre.setColorAt(0.773, bord);
    ombre.setColorAt(1.0, bord);
    pinceau.fillRect(pastille, ombre);
    pinceau.restore();

    // --- Le focus clavier --------------------------------------------------
    // Sans feuille de style, un widget peint ne montre pas qu'il a le focus : on le dessine,
    // avec la teinte de contour d'élément interactif (seuil 3:1, comme partout ailleurs).
    if (hasFocus()) {
        pinceau.setBrush(Qt::NoBrush);
        pinceau.setPen(QPen(QColor(Theme::bordureInteraction()), 2.0));
        pinceau.drawRoundedRect(piste.adjusted(1.0, 1.0, -1.0, -1.0), RAYON - 1.0,
                                RAYON - 1.0);
    }
}
