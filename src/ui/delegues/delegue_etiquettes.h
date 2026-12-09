// ----------------------------------------------------------------------------
// delegue_etiquettes.h
// Role : peindre la colonne « Etiquettes » du tableau des operations : des PUCES
//        rectangulaires portant leur nom ecrit, et non des pastilles rondes.
// Module : BO-3 (sprint 08)   Auteur : Stane   Date : 13/12/2026
// Remarque : c'est la premiere des quatre regles de differenciation demandees par le
//            Tech Lead le 11/12/2026 -- « la forme » :
//              - la CATEGORIE est une pastille RONDE de couleur (DeleguePastille, inchange) ;
//              - l'ETIQUETTE est une puce RECTANGULAIRE a fond tres clair, avec son texte
//                ecrit. Deux silhouettes reconnaissables meme en niveaux de gris : un disque
//                plein d'un cote, un rectangle clair de l'autre.
//            La deuxieme regle (le nom precede de #) est appliquee ici, et nulle part ailleurs :
//            un seul endroit ecrit le diese, donc aucun risque de voir « #maison » se
//            transformer en « maison » sur un ecran et pas sur l'autre.
//            La troisieme (une seule ligne, « +2 » si la place manque) est la raison d'etre
//            d'un delegue plutot que d'un simple texte : il MESURE avant de peindre.
// ----------------------------------------------------------------------------
#ifndef DELEGUE_ETIQUETTES_H
#define DELEGUE_ETIQUETTES_H

#include <QFontMetrics>
#include <QPixmap>
#include <QStyledItemDelegate>
#include <QStringList>

class QPainter;

// Peint la colonne des etiquettes : des puces rectangulaires nommees, jamais rognees.
// Il ne decide rien du contenu : il lit les roles du modele et mesure la place.
class DelegueEtiquettes : public QStyledItemDelegate
{
    Q_OBJECT

public:
    // Roles portes par le modele. Ils ne sont pas dans ModeleTransactions pour que le
    // delegue et le modele ne se citent pas l'un l'autre : deux constantes suffisent.
    enum
    {
        RoleNoms = Qt::UserRole + 10,     // QStringList des noms, dans l'ordre d'affichage
        RoleCouleurs = Qt::UserRole + 11  // QStringList des couleurs, meme ordre
    };

    // Mesures, nommees une seule fois (RT-15) : ce sont elles que les tests verifient.
    enum
    {
        HAUTEUR_PUCE = 18,   // hauteur d'une puce, alignee sur la ligne du tableau
        MARGE_PUCE = 6,      // marge interieure horizontale
        ECART_PUCE = 4,      // espace entre deux puces
        COTE_MARQUE = 8,     // cote du carre de couleur, a gauche du nom
        RAYON_PUCE = 4       // rayon des coins : un rectangle adouci, pas une pastille
    };

    explicit DelegueEtiquettes(QObject *parent = nullptr);

    void paint(QPainter *peintre, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;

    // La puce d'une etiquette, prete a poser comme icone dans une liste (dialogue de
    // saisie) : meme dessin que dans le tableau, une seule definition.
    static QPixmap puce(const QString &couleur, const QString &nom, const QString &fond);

    // Le carre de couleur seul, sans texte : pour une liste qui ecrit deja le nom a cote
    // (la gestion des etiquettes). Dessine avec exactement la meme teinte ajustee que la
    // puce du tableau, donc les deux ecrans ne peuvent pas diverger.
    static QPixmap marque(const QString &couleur, const QString &fond);

    // Le texte ecrit pour une etiquette : « # » + le nom. Regle 1 du Tech Lead, ecrite ici.
    static QString libelle(const QString &nom);

    // Combien de puces ENTIERES tiennent dans cette largeur, sachant qu'il faut garder la
    // place du « +N » quand tout ne tient pas. Publique parce que c'est la regle du repli, et
    // qu'une regle se verifie par un test plutot que par une capture d'ecran : a 200 px trois
    // puces courtes passent, a 80 px il n'en reste qu'une et un « +2 ».
    static int puces_visibles(int largeur_disponible, const QStringList &noms,
                              const QFontMetrics &metriques);

private:
    // Largeur qu'occuperait une puce, texte compris.
    static int largeur_puce(const QFontMetrics &metriques, const QString &nom);
};

#endif // DELEGUE_ETIQUETTES_H
