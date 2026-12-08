// ----------------------------------------------------------------------------
// delegue_pastille.cpp
// Role : implementation de delegue_pastille.h (BO-3, CO-9).
// Module : BO-3 / BO3-02   Auteur : Stane   Date : 08/12/2026
// ----------------------------------------------------------------------------
#include "delegue_pastille.h"

#include <QPainter>
#include <QStyleOptionViewItem>

DeleguePastille::DeleguePastille(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

void DeleguePastille::paint(QPainter *peintre, const QStyleOptionViewItem &option,
                            const QModelIndex &index) const
{
    // initStyleOption remplit l'option comme Qt le ferait (police, palette, etat, icone de la
    // vue) ; on ne change QUE la taille de la decoration, puis on laisse le delegue standard
    // peindre. Rien d'autre n'est reecrit : le style du produit reste maitre du reste.
    QStyleOptionViewItem reglage(option);
    initStyleOption(&reglage, index);
    reglage.decorationSize = QSize(COTE_PASTILLE, COTE_PASTILLE);
    QStyledItemDelegate::paint(peintre, reglage, index);
}

QSize DeleguePastille::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    QStyleOptionViewItem reglage(option);
    initStyleOption(&reglage, index);
    QSize taille = QStyledItemDelegate::sizeHint(reglage, index);
    // Jamais moins haut que la pastille plus 8 px : sans ce plancher, une ligne de liste
    // deroulante fait 18 px et la pastille de 14 px touche les deux bords.
    taille.setHeight(qMax(taille.height(), int(COTE_PASTILLE) + 8));
    return taille;
}
