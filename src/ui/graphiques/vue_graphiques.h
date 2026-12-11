// ----------------------------------------------------------------------------
// vue_graphiques.h
// Rôle : l'onglet « Graphiques » du tableau de bord (puis).
//
//
// Ce fichier n'est compile QUE si Qt Charts est present (graphiques.pri), et son
// contenu est en plus sous #ifdef : une inclusion accidentelle dans l'autre
// configuration ne produirait rien du tout, plutot qu'une erreur de compilation
// incomprehensible chez le professeur.
//
// Les deux vues sont declarees en QWidget* et non en QChartView* : ce fichier
// d'en-tete n'a ainsi aucune dependance a QtCharts, ce qui laisse a
// vue_graphiques.cpp le soin de porter le #include du module.
// ----------------------------------------------------------------------------
#ifdef CASHFLOOD_AVEC_GRAPHIQUES

#ifndef VUE_GRAPHIQUES_H
#define VUE_GRAPHIQUES_H

#include <QDate>
#include <QImage>
#include <QSize>
#include <QWidget>

// nombre de mois par defaut sur l'axe des barres (un semestre).
const int MOIS_AFFICHES_MAX = 6;

class QBoxLayout;
class QLabel;
class QCheckBox;
class QListWidget;
class QResizeEvent;
class QShowEvent;
class QPushButton;
class ServiceBudget;

class VueGraphiques : public QWidget
{
    Q_OBJECT

public:
    // Le service est preté, jamais possede : meme regle que les autres pages.
    explicit VueGraphiques(ServiceBudget *service, QWidget *parent = nullptr);

public slots:
    // Relit les donnees et redessine les deux series. Publique pour la fenetre (apres une
    // remise a zero) et pour la mesure, comme PageTableauDeBord::rafraichir(). SLOT depuis le
    // 10/12 : `theme_change` le declenche pour recolorer les series.
    void rafraichir();
    QImage capturer_categories(const QDate &date, const QSize &taille);

protected:
    // le nombre de mois dessines depend de la largeur disponible. Six mois dans
    // 250 px, Qt coupe les etiquettes ; quatre y tiennent entiers. Le changement ne se fait
    // qu'au franchissement d'un seuil, jamais a chaque pixel.
    void resizeEvent(QResizeEvent *evenement) override;
    void showEvent(QShowEvent *evenement) override;
    bool eventFilter(QObject *objet, QEvent *evenement) override;

private:
    void construire_interface();
    // Combien de mois l'axe peut-il porter entiers a cette largeur ?
    int mois_a_afficher() const;
    // Relit la largeur REELLE des vues et redessine ce qui doit l'etre : le nombre de mois
    // de l'axe, et la place de la legende du camembert.
    void ajuster_affichage();
    void dessiner_camembert(const QDate &aujourdhui);
    void dessiner_barres(const QDate &aujourdhui, bool animer_changement = false);

    ServiceBudget *m_service;

    QLabel *m_texte_etat = nullptr;
    QLabel *m_titre_categories = nullptr;
    QLabel *m_titre_mois = nullptr;
    QLabel *m_detail_mois = nullptr;
    QListWidget *m_liste_mois = nullptr;
    QCheckBox *m_animation_mois = nullptr;
    QCheckBox *m_compat_animation = nullptr;
    QPushButton *m_rejouer = nullptr;
    bool m_premiere_entree = true;
    bool m_rejeu_en_cours = false;
    QString m_signature_barres;
    bool m_signature_barres_connue = false;
    QDate m_mois_selectionne;
    int m_serie_selectionnee = -1;
    QLabel *m_detail_categories = nullptr;
    QListWidget *m_legende_categories = nullptr;
    QBoxLayout *m_disposition_categories = nullptr;
    int m_categorie_selectionnee = -1;

    // Les deux QChartView, gardees en QWidget* (voir la note d'en-tete).
    QWidget *m_vue_categories = nullptr;
    QWidget *m_vue_mois = nullptr;

    // nombre de mois reellement dessines (voir mois_a_afficher).
    int m_mois_a_affiches = MOIS_AFFICHES_MAX;
    // la legende du camembert passe sous la figure quand la carte est etroite --
    // a droite, elle n'avait plus la place d'ecrire « Alimentation (100 %) » (mesure du 10/12
    // a 960 x 600 : « Alimentation (10... »).
    bool m_legende_en_bas = false;

    Q_DISABLE_COPY(VueGraphiques)
};

#endif // VUE_GRAPHIQUES_H

#endif // CASHFLOOD_AVEC_GRAPHIQUES
