// ----------------------------------------------------------------------------
// delegue_etiquettes.cpp
// Role : implementation de delegue_etiquettes.h.
// Module : BO-3 (sprint 08)   Auteur : Stane   Date : 13/12/2026
// ----------------------------------------------------------------------------
#include "delegue_etiquettes.h"

#include <QApplication>
#include <QFontMetrics>
#include <QPainter>
#include <QStyle>
#include <QStyleOptionViewItem>

#include "core/modele/palette_categories.h"
#include "ui/theme.h"

namespace {

// Fond de la puce : la teinte de l'etiquette, tres desaturee. 0x28 d'alpha (16 %) en clair,
// 0x33 (20 %) en sombre : sur une surface sombre, un fond trop pale deviendrait un rectangle
// blanc qui attire l'oeil plus que le texte.
QColor fond_de_puce(const QString &couleur)
{
    QColor teinte(couleur);
    if (!teinte.isValid()) {
        // Aucune couleur connue : puce grise, celle du neutre du produit. On ne laisse jamais
        // une etiquette sans marque -- l'utilisateur croirait la colonne cassee.
        teinte = QColor(PaletteCategories::neutre());
    }
    const bool est_sombre = Theme::mode_courant() == Theme::Mode::Sombre;
    teinte.setAlpha(est_sombre ? 0x33 : 0x28);
    return teinte;
}

} // namespace

DelegueEtiquettes::DelegueEtiquettes(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QString DelegueEtiquettes::libelle(const QString &nom)
{
    // Regle 1 du Tech Lead (11/12/2026) : « la categorie garde son intitule, l'etiquette
    // s'affiche precedee d'un # ». Un signe, pas un mot de plus.
    return QStringLiteral("#") + nom;
}

int DelegueEtiquettes::largeur_puce(const QFontMetrics &metriques, const QString &nom)
{
    return MARGE_PUCE + COTE_MARQUE + ECART_PUCE + metriques.boundingRect(libelle(nom)).width()
           + MARGE_PUCE;
}

int DelegueEtiquettes::puces_visibles(int largeur_disponible, const QStringList &noms,
                                     const QFontMetrics &metriques)
{
    if (noms.isEmpty()) {
        return 0;
    }

    int total = 0;
    for (const QString &nom : noms) {
        total += largeur_puce(metriques, nom) + ECART_PUCE;
    }
    if (total - ECART_PUCE <= largeur_disponible) {
        return noms.size();   // tout tient : pas de « +N »
    }

    // Il faut laisser la place du « +N ». On rend le nombre de puces qui tiennent AVANT lui,
    // et on s'arrete des la premiere qui ne tient pas -- on ne saute jamais une puce pour en
    // afficher une plus courte, ce qui donnerait un ordre faux.
    const int reserve = MARGE_PUCE * 2 + metriques.boundingRect(QStringLiteral("+00")).width()
                        + ECART_PUCE;
    int utilise = 0;
    int visibles = 0;
    for (const QString &nom : noms) {
        const int largeur = largeur_puce(metriques, nom) + ECART_PUCE;
        if (utilise + largeur + reserve > largeur_disponible) {
            break;
        }
        utilise += largeur;
        ++visibles;
    }
    return visibles;
}

QPixmap DelegueEtiquettes::marque(const QString &couleur, const QString &fond)
{
    const int cote = COTE_MARQUE + MARGE_PUCE;
    QPixmap image(cote, cote);
    image.fill(Qt::transparent);

    QPainter peintre(&image);
    peintre.setRenderHint(QPainter::Antialiasing, true);
    peintre.setPen(Qt::NoPen);
    const QString surface = fond.isEmpty() ? Theme::fondSurface() : fond;
    peintre.setBrush(QColor(PaletteCategories::teinte_lisible(couleur, surface)));
    const int rayon_marque = 2;
    peintre.drawRoundedRect(QRect(MARGE_PUCE / 2, MARGE_PUCE / 2, COTE_MARQUE, COTE_MARQUE),
                            rayon_marque, rayon_marque);
    return image;
}

QPixmap DelegueEtiquettes::puce(const QString &couleur, const QString &nom, const QString &fond)
{
    const QFontMetrics metriques(QApplication::font());
    const int largeur = largeur_puce(metriques, nom);
    const int hauteur = HAUTEUR_PUCE;

    QPixmap image(largeur, hauteur);
    image.fill(Qt::transparent);

    QPainter peintre(&image);
    peintre.setRenderHint(QPainter::Antialiasing, true);

    const QRect rectangle(0, 0, largeur - 1, hauteur - 1);
    peintre.setPen(Qt::NoPen);
    peintre.setBrush(fond_de_puce(couleur));
    peintre.drawRoundedRect(rectangle, RAYON_PUCE, RAYON_PUCE);

    // Marque de couleur : la teinte ENREGISTREE, ajustee pour rester visible sur la surface
    // (PaletteCategories::teinte_lisible). La valeur en base n'est jamais touchee.
    const QString surface = fond.isEmpty() ? Theme::fondSurface() : fond;
    peintre.setBrush(QColor(PaletteCategories::teinte_lisible(couleur, surface)));
    // Rayon des coins de la marque : 2 px, assez pour adoucir, trop peu pour faire un rond.
    const int rayon_marque = 2;
    const int y = (hauteur - COTE_MARQUE) / 2;
    peintre.drawRoundedRect(QRect(MARGE_PUCE, y, COTE_MARQUE, COTE_MARQUE), rayon_marque,
                            rayon_marque);

    peintre.setPen(QColor(Theme::textePrincipal()));
    peintre.setFont(QApplication::font());
    const QRect zone_texte(MARGE_PUCE + COTE_MARQUE + ECART_PUCE, 0,
                           largeur - MARGE_PUCE * 2 - COTE_MARQUE - ECART_PUCE, hauteur);
    peintre.drawText(zone_texte, Qt::AlignLeft | Qt::AlignVCenter, libelle(nom));

    peintre.end();
    return image;
}

void DelegueEtiquettes::paint(QPainter *peintre, const QStyleOptionViewItem &option,
                              const QModelIndex &index) const
{
    // 1. Le fond, la selection et l'alternance : c'est le style du produit qui les peint,
    //    pas nous. On lui demande exactement ce qu'il ferait, en lui retirant le texte --
    //    sinon le nom des etiquettes serait ecrit une fois par le style et une fois par nous.
    QStyleOptionViewItem fond_option(option);
    initStyleOption(&fond_option, index);
    fond_option.text.clear();
    const QWidget *widget = option.widget;
    QStyle *style = widget != nullptr ? widget->style() : QApplication::style();
    style->drawControl(QStyle::CE_ItemViewItem, &fond_option, peintre, widget);

    const QStringList noms = index.data(RoleNoms).toStringList();
    const QStringList couleurs = index.data(RoleCouleurs).toStringList();
    if (noms.isEmpty()) {
        // Aucune etiquette : case VIDE, pas de puce grise (cas limite de la fiche). Une puce
        // grise laisserait croire a une etiquette sans nom.
        return;
    }

    const QFontMetrics metriques(option.font);
    const QString surface = Theme::fondSurface();

    // La zone utile, moins une marge a droite : sans elle, la derniere puce colle au bord de
    // la cellule et parait coupee.
    QRect zone = option.rect.adjusted(4, 0, -6, 0);
    int x = zone.left();
    const int y = zone.center().y() - HAUTEUR_PUCE / 2;

    peintre->save();
    peintre->setRenderHint(QPainter::Antialiasing, true);

    // La troisieme regle du Tech Lead : « plusieurs etiquettes, sur une seule ligne avec +2
    // si la place manque ». On MESURE d'abord (puces_visibles), on peint ensuite : un nom
    // n'est jamais rogne en deux morceaux, un nom tronque ne se lit pas alors qu'un « +2 » se
    // comprend, et l'infobulle donne les noms complets.
    const int visibles = puces_visibles(zone.width(), noms, metriques);

    for (int i = 0; i < noms.size(); ++i) {
        const QString nom = noms.at(i);
        const QString couleur = i < couleurs.size() ? couleurs.at(i) : QString();

        if (i >= visibles) {
            const QString suite = QStringLiteral("+%1").arg(noms.size() - visibles);
            const int largeur_suite = MARGE_PUCE * 2 + metriques.boundingRect(suite).width();
            if ((x + largeur_suite) > zone.right()) {
                break;   // meme « +N » ne tient plus : on s'arrete, l'infobulle dit le reste
            }

            const QRect rectangle(x, y, largeur_suite, HAUTEUR_PUCE);
            peintre->setPen(Qt::NoPen);
            peintre->setBrush(QColor(Theme::bordure()));
            peintre->drawRoundedRect(rectangle, RAYON_PUCE, RAYON_PUCE);
            peintre->setPen(QColor(Theme::texteSecondaire()));
            peintre->drawText(rectangle, Qt::AlignCenter, suite);
            break;
        }

        const int largeur = largeur_puce(metriques, nom);
        const QRect rectangle(x, y, largeur, HAUTEUR_PUCE);
        peintre->setPen(Qt::NoPen);
        peintre->setBrush(fond_de_puce(couleur));
        peintre->drawRoundedRect(rectangle, RAYON_PUCE, RAYON_PUCE);

        peintre->setBrush(QColor(PaletteCategories::teinte_lisible(couleur, surface)));
        peintre->drawRoundedRect(
            QRect(x + MARGE_PUCE, y + (HAUTEUR_PUCE - COTE_MARQUE) / 2, COTE_MARQUE,
                  COTE_MARQUE),
            2, 2);

        peintre->setPen(QColor(Theme::textePrincipal()));
        const QRect zone_texte(x + MARGE_PUCE + COTE_MARQUE + ECART_PUCE, y,
                               largeur - MARGE_PUCE * 2 - COTE_MARQUE - ECART_PUCE, HAUTEUR_PUCE);
        peintre->drawText(zone_texte, Qt::AlignLeft | Qt::AlignVCenter, libelle(nom));

        x += largeur + ECART_PUCE;
    }

    peintre->restore();
}

QSize DelegueEtiquettes::sizeHint(const QStyleOptionViewItem &option,
                                  const QModelIndex &index) const
{
    // Hauteur d'une ligne de tableau, largeur d'une puce : la colonne se dimensionne sur son
    // contenu quand elle le peut (voir PageTransactions).
    const QStringList noms = index.data(RoleNoms).toStringList();
    if (noms.isEmpty()) {
        return QStyledItemDelegate::sizeHint(option, index);
    }
    const QFontMetrics metriques(option.font);
    return QSize(largeur_puce(metriques, noms.first()) + 12, HAUTEUR_PUCE + 8);
}
