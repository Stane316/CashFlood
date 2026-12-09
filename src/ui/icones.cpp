// ----------------------------------------------------------------------------
// icones.cpp
// Role : implementation de icones.h (SVG Lucide recolorés, repli QPainter).
// Module : M8-U lot U-3, refonte au Lot 1 sprint 02   Auteur : Stane
// Date : 03/12/2026, refonte le 09/12/2026
// Remarque : trois choses vivent ici, dans cet ordre et pas un autre :
//            1. le RENDU SVG (chemins ci-dessous) : le fichier Lucide porte
//               `currentColor` et `stroke-width="2"` ; on remplace l'un par la
//               couleur demandee et l'autre par l'epaisseur du produit (1,6),
//               puis QSvgRenderer dessine a deux fois la resolution ;
//            2. le REPLI QPainter (tracés du lot U-3), compile si l'installation
//               Qt n'a pas le module Svg (qtHaveModule(svg) dans ui.pri) ;
//            3. le MOTEUR d'icone de bouton, qui sait peindre l'etat DESACTIVE
//               (ce que QIcon ne sait pas faire avec de simples pixmaps).
//            Le cache de pixmaps est vide a chaque theme_change() : une icone
//            demandee apres un changement de theme est donc rendue a nouveau.
// ----------------------------------------------------------------------------
#include "icones.h"

#include <QFile>
#include <QHash>
#include <QIconEngine>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

#ifdef CASHFLOOD_AVEC_ICONES_SVG
#include <QSvgRenderer>
#endif

#include "theme.h"

namespace
{
// Toutes les icones sont dessinees dans un carre de 24 unitees (la grille de
// Lucide), puis mises a l'echelle. Une seule epaisseur de trait (1.6 unite) :
// c'est ce qui donne la meme « famille » visuelle a l'ensemble.
const qreal GRILLE = 24.0;
const qreal TRAIT = 1.6;
// Deux fois la resolution demandee : l'icone reste nette sur un ecran a densite
// elevee, et a 125 % / 150 % sous Windows (D-ICONES).
const qreal RAPPORT = 2.0;

// ---------------------------------------------------------------------------
// Le nom du fichier de chaque icone. Une seule table, et c'est la seule chose a
// toucher pour ajouter une icone : le .qrc, le test et la revue la lisent.
// ---------------------------------------------------------------------------
QString fichier_de(Icones::Nom icone)
{
    switch (icone) {
    case Icones::Nom::Comptes:       return QStringLiteral("comptes");
    case Icones::Nom::Transactions:  return QStringLiteral("transactions");
    case Icones::Nom::Budgets:       return QStringLiteral("budgets");
    case Icones::Nom::Categories:    return QStringLiteral("categories");
    case Icones::Nom::Reglages:      return QStringLiteral("reglages");
    case Icones::Nom::Ajouter:       return QStringLiteral("ajouter");
    case Icones::Nom::Modifier:      return QStringLiteral("modifier");
    case Icones::Nom::Supprimer:     return QStringLiteral("supprimer");
    case Icones::Nom::Monter:        return QStringLiteral("monter");
    case Icones::Nom::Descendre:     return QStringLiteral("descendre");
    case Icones::Nom::Rechercher:    return QStringLiteral("rechercher");
    case Icones::Nom::Succes:        return QStringLiteral("succes");
    case Icones::Nom::Attention:     return QStringLiteral("attention");
    case Icones::Nom::Erreur:        return QStringLiteral("erreur");
    case Icones::Nom::Vide:          return QStringLiteral("vide");
    case Icones::Nom::TableauDeBord: return QStringLiteral("tableau_de_bord");
    case Icones::Nom::Exporter:      return QStringLiteral("exporter");
    case Icones::Nom::Importer:      return QStringLiteral("importer");
    case Icones::Nom::Filtres:       return QStringLiteral("filtres");
    case Icones::Nom::Fermer:        return QStringLiteral("fermer");
    case Icones::Nom::Calendrier:    return QStringLiteral("calendrier");
    case Icones::Nom::Graphiques:    return QStringLiteral("graphiques");
    case Icones::Nom::Argent:        return QStringLiteral("argent");
    case Icones::Nom::Reinitialiser: return QStringLiteral("reinitialiser");
    case Icones::Nom::Aide:          return QStringLiteral("aide");
    case Icones::Nom::Info:          return QStringLiteral("info");
    case Icones::Nom::FlecheGauche:  return QStringLiteral("fleche_gauche");
    case Icones::Nom::FlecheDroite:  return QStringLiteral("fleche_droite");
    case Icones::Nom::ChevronGauche: return QStringLiteral("chevron_gauche");
    case Icones::Nom::ChevronDroite: return QStringLiteral("chevron_droite");
    case Icones::Nom::Liste:         return QStringLiteral("liste");
    case Icones::Nom::Enregistrer:   return QStringLiteral("enregistrer");
    case Icones::Nom::Afficher:      return QStringLiteral("afficher");
    case Icones::Nom::Ouvrir:        return QStringLiteral("ouvrir");
    case Icones::Nom::Soleil:        return QStringLiteral("soleil");
    case Icones::Nom::Lune:          return QStringLiteral("lune");
    case Icones::Nom::Aucune:        break;
    }
    return QString();
}

QString chemin_de(Icones::Nom icone)
{
    const QString cle = fichier_de(icone);
    return cle.isEmpty() ? QString()
                         : QStringLiteral(":/icones/%1.svg").arg(cle);
}

// ---------------------------------------------------------------------------
// Le trace de repli (lot U-3), conserve tel quel : il ne sert que si le module
// Svg manque a l'installation Qt. Il ne connait que les seize noms d'origine ;
// les dix-huit du sprint 02 n'existent qu'en SVG, et le disent.
// ---------------------------------------------------------------------------
void dessiner(QPainter &peintre, Icones::Nom nom)
{
    // Le stylo (couleur et epaisseur) est pose par l'appelant : cette fonction ne
    // connait que la GEOMETRIE du trace, jamais une couleur.
    switch (nom) {
    case Icones::Nom::Comptes:
        // Carte a puce : contour + bande magnetique.
        peintre.drawRoundedRect(QRectF(2.5, 5.5, 19.0, 13.0), 2.5, 2.5);
        peintre.drawLine(QPointF(2.5, 10.0), QPointF(21.5, 10.0));
        peintre.drawLine(QPointF(6.5, 14.5), QPointF(11.0, 14.5));
        break;

    case Icones::Nom::Transactions: {
        // Deux fleches opposees : une entree, une sortie.
        peintre.drawLine(QPointF(7.0, 4.5), QPointF(7.0, 19.5));
        peintre.drawLine(QPointF(7.0, 19.5), QPointF(4.0, 16.5));
        peintre.drawLine(QPointF(7.0, 19.5), QPointF(10.0, 16.5));
        peintre.drawLine(QPointF(17.0, 19.5), QPointF(17.0, 4.5));
        peintre.drawLine(QPointF(17.0, 4.5), QPointF(14.0, 7.5));
        peintre.drawLine(QPointF(17.0, 4.5), QPointF(20.0, 7.5));
        break;
    }

    case Icones::Nom::Budgets:
        peintre.drawEllipse(QPointF(12.0, 12.0), 8.5, 8.5);
        peintre.drawEllipse(QPointF(12.0, 12.0), 4.0, 4.0);
        peintre.drawLine(QPointF(12.0, 12.0), QPointF(18.0, 6.0));
        break;

    case Icones::Nom::Categories: {
        // Etiquette a coin coupe.
        QPainterPath chemin;
        chemin.moveTo(3.0, 11.5);
        chemin.lineTo(11.5, 3.0);
        chemin.lineTo(20.5, 3.0);
        chemin.lineTo(20.5, 12.0);
        chemin.lineTo(12.0, 20.5);
        chemin.closeSubpath();
        peintre.drawPath(chemin);
        peintre.drawEllipse(QPointF(16.0, 7.5), 1.6, 1.6);
        break;
    }

    case Icones::Nom::Reglages:
        peintre.drawEllipse(QPointF(12.0, 12.0), 3.0, 3.0);
        peintre.drawEllipse(QPointF(12.0, 12.0), 8.5, 8.5);
        for (int i = 0; i < 8; ++i) {
            const qreal angle = i * M_PI / 4.0;
            peintre.drawLine(QPointF(12.0 + qCos(angle) * 8.5, 12.0 + qSin(angle) * 8.5),
                             QPointF(12.0 + qCos(angle) * 10.5, 12.0 + qSin(angle) * 10.5));
        }
        break;

    case Icones::Nom::Ajouter:
        peintre.drawLine(QPointF(12.0, 4.0), QPointF(12.0, 20.0));
        peintre.drawLine(QPointF(4.0, 12.0), QPointF(20.0, 12.0));
        break;

    case Icones::Nom::Modifier: {
        // Crayon incline.
        QPainterPath chemin;
        chemin.moveTo(4.0, 20.0);
        chemin.lineTo(5.0, 15.5);
        chemin.lineTo(16.5, 4.0);
        chemin.lineTo(20.0, 7.5);
        chemin.lineTo(8.5, 19.0);
        chemin.closeSubpath();
        peintre.drawPath(chemin);
        peintre.drawLine(QPointF(14.5, 6.0), QPointF(18.0, 9.5));
        break;
    }

    case Icones::Nom::Supprimer:
        peintre.drawLine(QPointF(4.0, 6.5), QPointF(20.0, 6.5));
        peintre.drawLine(QPointF(9.5, 6.5), QPointF(9.5, 3.5));
        peintre.drawLine(QPointF(9.5, 3.5), QPointF(14.5, 3.5));
        peintre.drawLine(QPointF(14.5, 3.5), QPointF(14.5, 6.5));
        peintre.drawLine(QPointF(6.0, 6.5), QPointF(7.0, 20.5));
        peintre.drawLine(QPointF(7.0, 20.5), QPointF(17.0, 20.5));
        peintre.drawLine(QPointF(17.0, 20.5), QPointF(18.0, 6.5));
        peintre.drawLine(QPointF(10.0, 10.0), QPointF(10.5, 17.0));
        peintre.drawLine(QPointF(14.0, 10.0), QPointF(13.5, 17.0));
        break;

    case Icones::Nom::Monter:
        peintre.drawLine(QPointF(5.0, 15.0), QPointF(12.0, 8.0));
        peintre.drawLine(QPointF(12.0, 8.0), QPointF(19.0, 15.0));
        break;

    case Icones::Nom::Descendre:
        peintre.drawLine(QPointF(5.0, 9.0), QPointF(12.0, 16.0));
        peintre.drawLine(QPointF(12.0, 16.0), QPointF(19.0, 9.0));
        break;

    case Icones::Nom::Rechercher:
        peintre.drawEllipse(QPointF(10.5, 10.5), 6.5, 6.5);
        peintre.drawLine(QPointF(15.5, 15.5), QPointF(20.5, 20.5));
        break;

    case Icones::Nom::Succes:
        peintre.drawEllipse(QPointF(12.0, 12.0), 8.5, 8.5);
        peintre.drawLine(QPointF(7.5, 12.5), QPointF(10.5, 15.5));
        peintre.drawLine(QPointF(10.5, 15.5), QPointF(16.5, 8.5));
        break;

    case Icones::Nom::Attention: {
        QPainterPath chemin;
        chemin.moveTo(12.0, 3.5);
        chemin.lineTo(21.0, 20.0);
        chemin.lineTo(3.0, 20.0);
        chemin.closeSubpath();
        peintre.drawPath(chemin);
        peintre.drawLine(QPointF(12.0, 9.0), QPointF(12.0, 14.0));
        peintre.drawPoint(QPointF(12.0, 17.0));
        break;
    }

    case Icones::Nom::Erreur:
        peintre.drawEllipse(QPointF(12.0, 12.0), 8.5, 8.5);
        peintre.drawLine(QPointF(9.0, 9.0), QPointF(15.0, 15.0));
        peintre.drawLine(QPointF(15.0, 9.0), QPointF(9.0, 15.0));
        break;

    case Icones::Nom::Vide:
        // Boite ouverte : le geste d'accueil d'un etat vide.
        peintre.drawLine(QPointF(3.5, 13.0), QPointF(7.5, 13.0));
        peintre.drawLine(QPointF(7.5, 13.0), QPointF(9.0, 16.0));
        peintre.drawLine(QPointF(9.0, 16.0), QPointF(15.0, 16.0));
        peintre.drawLine(QPointF(15.0, 16.0), QPointF(16.5, 13.0));
        peintre.drawLine(QPointF(16.5, 13.0), QPointF(20.5, 13.0));
        peintre.drawLine(QPointF(20.5, 13.0), QPointF(20.5, 20.0));
        peintre.drawLine(QPointF(20.5, 20.0), QPointF(3.5, 20.0));
        peintre.drawLine(QPointF(3.5, 20.0), QPointF(3.5, 13.0));
        peintre.drawLine(QPointF(12.0, 3.5), QPointF(12.0, 10.5));
        peintre.drawLine(QPointF(12.0, 10.5), QPointF(9.5, 8.0));
        peintre.drawLine(QPointF(12.0, 10.5), QPointF(14.5, 8.0));
        break;

    case Icones::Nom::TableauDeBord:
        peintre.drawEllipse(QPointF(12.0, 12.0), 8.5, 8.5);
        peintre.drawLine(QPointF(12.0, 12.0), QPointF(12.0, 5.5));
        peintre.drawLine(QPointF(12.0, 12.0), QPointF(17.0, 15.0));
        peintre.drawLine(QPointF(12.0, 12.0), QPointF(6.5, 16.0));
        break;

    // Les dix-huit icones du sprint 02 n'ont pas de trace QPainter : elles
    // n'existent qu'en SVG. En repli, elles ne sont simplement pas dessinees ;
    // c'est dit, et le test de rendu le verifie quand le module Svg est la.
    case Icones::Nom::Exporter:
    case Icones::Nom::Importer:
    case Icones::Nom::Filtres:
    case Icones::Nom::Fermer:
    case Icones::Nom::Calendrier:
    case Icones::Nom::Graphiques:
    case Icones::Nom::Argent:
    case Icones::Nom::Reinitialiser:
    case Icones::Nom::Aide:
    case Icones::Nom::Info:
    case Icones::Nom::FlecheGauche:
    case Icones::Nom::FlecheDroite:
    case Icones::Nom::ChevronGauche:
    case Icones::Nom::ChevronDroite:
    case Icones::Nom::Liste:
    case Icones::Nom::Enregistrer:
    case Icones::Nom::Afficher:
    case Icones::Nom::Ouvrir:
    // Les deux du Lot 2 (soleil, lune) sont dans le meme cas : SVG seulement.
    case Icones::Nom::Soleil:
    case Icones::Nom::Lune:
    case Icones::Nom::Aucune:
        break;
    }
}

// ---------------------------------------------------------------------------
// Le cache. Les SVG sont lus une fois (le fichier ne change pas) ; les pixmaps
// rendus sont gardes par (fichier, taille, couleur) — donc une entree par theme.
// theme_change() vide les pixmaps : rien ne reste d'un theme a l'autre.
// ---------------------------------------------------------------------------
QHash<QString, QByteArray> &cache_svg()
{
    static QHash<QString, QByteArray> cache;
    return cache;
}

QHash<QString, QPixmap> &cache_pixmaps()
{
    static QHash<QString, QPixmap> cache;
    return cache;
}

class Oublieur : public QObject
{
    Q_OBJECT

public slots:
    // Un changement de theme ne laisse aucun pixmap de l'ancien monde.
    void oublier() { cache_pixmaps().clear(); }
};

// Le veilleur est un objet STATIQUE, avec un contexte : la fiche du sprint 02
// signale le piege (une lambda sans contexte plante apres la destruction d'un
// dialogue). Ici il n'y a justement ni lambda ni objet ephemere.
Oublieur *veilleur()
{
    static Oublieur veilleur_unique;
    static bool branche = false;
    if (!branche) {
        QObject::connect(Theme::notificateur(), &NotificateurTheme::theme_change,
                         &veilleur_unique, &Oublieur::oublier);
        branche = true;
    }
    return &veilleur_unique;
}

QByteArray charger(const QString &chemin, const QColor &couleur)
{
    QByteArray svg;
    if (cache_svg().contains(chemin)) {
        svg = cache_svg().value(chemin);
    } else {
        QFile fichier(chemin);
        if (!fichier.open(QIODevice::ReadOnly)) {
            return QByteArray();
        }
        svg = fichier.readAll();
        fichier.close();
        if (svg.isEmpty()) {
            return QByteArray();
        }
        cache_svg().insert(chemin, svg);
    }

    // La recoloration : c'est TOUTE la technique du sprint. Le fichier Lucide
    // porte stroke="currentColor" ; on le remplace par la teinte demandee.
    svg.replace("currentColor", couleur.name().toLatin1());
    // L'epaisseur du produit (1,6 unite sur 24) et non celle de Lucide (2) :
    // le depot a deja sa valeur, on la garde (fiche du sprint, §2).
    svg.replace("stroke-width=\"2\"", "stroke-width=\"" + QByteArray::number(TRAIT) + "\"");
    return svg;
}

// Le rendu de repli a besoin du NOM, que rendre() n'a plus (il ne connait que
// le chemin). Deux surcharges, pour ne pas melanger les deux mondes.
QPixmap rendre_nom(Icones::Nom nom, int taille, const QColor &couleur,
                   qreal rapport = RAPPORT)
{
    if (nom == Icones::Nom::Aucune) {
        return QPixmap();
    }

    const QString chemin = chemin_de(nom);
    const QString cle = chemin + QLatin1Char('|') + QString::number(taille)
                        + QLatin1Char('|') + couleur.name()
                        + QLatin1Char('|') + QString::number(rapport);
    if (cache_pixmaps().contains(cle)) {
        return cache_pixmaps().value(cle);
    }

    const int cote = qRound(taille * rapport);
    QPixmap image(cote, cote);
    image.fill(Qt::transparent);

#ifdef CASHFLOOD_AVEC_ICONES_SVG
    const QByteArray svg = charger(chemin, couleur);
    if (!svg.isEmpty()) {
        QSvgRenderer moteur(svg);
        if (moteur.isValid()) {
            // ATTENTION, defaut trouve a la capture du 09/12/2026 : un QPainter cree
            // sur un pixmap qui porte deja un devicePixelRatio applique lui-meme le
            // facteur, et QSvgRenderer::render(peintre) — sans rectangle — vise alors
            // un viewport DEUX FOIS trop grand. Les icones sortaient agrandies et
            // rognees (un « plus » reduit a un coin). On dessine donc SANS ratio,
            // dans le rectangle en pixels reels, et on pose le ratio APRES.
            QPainter peintre(&image);
            peintre.setRenderHint(QPainter::Antialiasing, true);
            moteur.render(&peintre, QRectF(0, 0, cote, cote));
            peintre.end();
            image.setDevicePixelRatio(rapport);
            cache_pixmaps().insert(cle, image);
            return image;
        }
    }
#endif

    QPainter peintre(&image);
    peintre.setRenderHint(QPainter::Antialiasing, true);
    peintre.scale((taille * rapport) / GRILLE, (taille * rapport) / GRILLE);
    QPen stylo(couleur, TRAIT);
    stylo.setCapStyle(Qt::RoundCap);
    stylo.setJoinStyle(Qt::RoundJoin);
    peintre.setPen(stylo);
    peintre.setBrush(Qt::NoBrush);
    dessiner(peintre, nom);
    peintre.end();
    return image;
}

// ---------------------------------------------------------------------------
// Le moteur d'icone de bouton : QIcon ne sait pas peindre un etat desactive
// different avec de simples pixmaps ; un moteur, si (mode recu a chaque appel).
// ---------------------------------------------------------------------------
class MoteurIcone : public QIconEngine
{
public:
    MoteurIcone(Icones::Nom nom, int taille, const QColor &normale,
                const QColor &desactivee)
        : m_nom(nom)
        , m_taille(taille)
        , m_normale(normale)
        , m_desactivee(desactivee)
    {
    }

    void paint(QPainter *peintre, const QRect &rect, QIcon::Mode mode,
               QIcon::State state) override
    {
        peintre->drawPixmap(rect, pixmap(rect.size(), mode, state));
    }

    QPixmap pixmap(const QSize &taille, QIcon::Mode mode, QIcon::State) override
    {
        // L'etat desactive a SA couleur : c'est le defaut corrige par le sprint.
        const QColor couleur = (mode == QIcon::Disabled) ? m_desactivee : m_normale;
        const int cote = (taille.width() > 0) ? taille.width() : m_taille;
        // RAPPORT 1, et pas 2 : un moteur doit rendre un pixmap de la taille
        // DEMANDEE, en pixels reels. Rendre 32 px pour une demande de 16 faisait
        // croire a Qt que l'icone mesurait 32 : la place du texte du bouton
        // diminuait d'autant, et le dernier caractere sortait rogne
        // (« Supprimer » s'affichait « Supprime ») — mesure du 09/12/2026.
        // La nettete reste : sur un ecran a densite 2, Qt demande 32 et l'icone
        // est rendue a 32.
        return rendre_nom(m_nom, cote, couleur, 1.0);
    }

    QIconEngine *clone() const override { return new MoteurIcone(*this); }

    QString key() const override
    {
        // La cle dit tout ce qui distingue deux icones : Qt ne reutilise pas un
        // cache d'une icone a l'autre.
        return QStringLiteral("lucide:%1:%2:%3:%4")
            .arg(fichier_de(m_nom))
            .arg(m_taille)
            .arg(m_normale.name(), m_desactivee.name());
    }

private:
    Icones::Nom m_nom;
    int m_taille;
    QColor m_normale;
    QColor m_desactivee;
};
} // namespace

QPixmap Icones::pixmap(Nom nom, int taille, const QColor &couleur)
{
    veilleur(); // la veille du theme est posee au premier usage
    if (nom == Nom::Aucune) {
        QPixmap vide(qRound(taille * RAPPORT), qRound(taille * RAPPORT));
        vide.setDevicePixelRatio(RAPPORT);
        vide.fill(Qt::transparent);
        return vide;
    }
    return rendre_nom(nom, taille, couleur);
}

QIcon Icones::deux_etats(Nom nom, int taille, const QColor &au_repos, const QColor &actif)
{
    // Meme semantique qu'avant le sprint 02 : repos pour l'etat normal, actif
    // pour l'etat coche. Rien d'autre ne change pour les appelants.
    //
    // Rapport 1, comme le moteur : dans un QIcon, un pixmap doit faire la taille
    // DEMANDEE en pixels reels. Un pixmap de 32 px declare « 16 » faisait croire a
    // Qt que l'icone mesurait 32, et la place du texte du bouton diminuait d'autant.
    QIcon icone;
    icone.addPixmap(rendre_nom(nom, taille, au_repos, 1.0), QIcon::Normal, QIcon::Off);
    icone.addPixmap(rendre_nom(nom, taille, actif, 1.0), QIcon::Normal, QIcon::On);
    icone.addPixmap(rendre_nom(nom, taille, actif, 1.0), QIcon::Active, QIcon::Off);
    icone.addPixmap(rendre_nom(nom, taille, au_repos, 1.0), QIcon::Disabled, QIcon::Off);
    return icone;
}

QIcon Icones::icone_bouton(Nom nom, int taille, const QColor &normale,
                           const QColor &desactivee)
{
    veilleur();
    return QIcon(new MoteurIcone(nom, taille, normale, desactivee));
}

QVector<Icones::Nom> Icones::toutes()
{
    // Les 36 noms qui ont un fichier. Aucune : pas de fichier, pas dans la liste.
    return {
        Nom::Comptes, Nom::Transactions, Nom::Budgets, Nom::Categories,
        Nom::Reglages, Nom::Ajouter, Nom::Modifier, Nom::Supprimer,
        Nom::Monter, Nom::Descendre, Nom::Rechercher, Nom::Succes,
        Nom::Attention, Nom::Erreur, Nom::Vide, Nom::TableauDeBord,
        Nom::Exporter, Nom::Importer, Nom::Filtres, Nom::Fermer,
        Nom::Calendrier, Nom::Graphiques, Nom::Argent, Nom::Reinitialiser,
        Nom::Aide, Nom::Info, Nom::FlecheGauche, Nom::FlecheDroite,
        Nom::ChevronGauche, Nom::ChevronDroite, Nom::Liste, Nom::Enregistrer,
        Nom::Afficher, Nom::Ouvrir,
        Nom::Soleil, Nom::Lune
    };
}

QString Icones::nom(Nom icone)
{
    return fichier_de(icone);
}

QString Icones::fichier(Nom icone)
{
    return chemin_de(icone);
}

#include "icones.moc"
