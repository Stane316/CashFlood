// ----------------------------------------------------------------------------
// delegue_pastille.h
// Role : donner sa taille a la pastille dans les listes deroulantes des categories
//        (BO-3, CO-9). Un delegue, et non un simple setItemIcon : l'icone d'un element de
//        liste est dessinee a la taille d'icone du style, 16 px par defaut, ou la pastille
//        cerclée et vide se confond avec un point de suspension.
// Module : BO-3 / BO3-02   Auteur : Stane   Date : 08/12/2026
// Remarque : le delegue ne dessine rien lui-meme : il agrandit la decoration et laisse
//            QStyledItemDelegate faire le reste (fond, selection, texte, elision). C'est ce
//            qui garantit le meme rendu que les autres listes du produit, theme compris.
// ----------------------------------------------------------------------------
#ifndef DELEGUE_PASTILLE_H
#define DELEGUE_PASTILLE_H

#include <QStyledItemDelegate>

class DeleguePastille : public QStyledItemDelegate
{
    Q_OBJECT

public:
    // Cote de la pastille dans la liste. 14 px : assez pour que le cercle des categories
    // sans couleur se lise, assez peu pour ne pas allonger la ligne.
    enum { COTE_PASTILLE = 14 };

    explicit DeleguePastille(QObject *parent = nullptr);

    void paint(QPainter *peintre, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
};

#endif // DELEGUE_PASTILLE_H
