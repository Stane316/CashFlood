// ----------------------------------------------------------------------------
// vue_graphiques.h
// Rôle    : l'onglet « Graphiques » du tableau de bord (BO-1, S11a puis S11b).
// Module  : BO-1 (graphiques sous garde)   Exigence : R-2 du Dossier 01.
// Auteur  : Stane                          Date : 08/12/2026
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
#include <QWidget>

class QLabel;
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
    // 10/12 (BO-4) : `theme_change()` le declenche pour recolorer les series.
    void rafraichir();

private:
    void construire_interface();
    void dessiner_camembert(const QDate &aujourdhui);
    void dessiner_barres(const QDate &aujourdhui);

    ServiceBudget *m_service;

    QLabel *m_texte_etat = nullptr;
    QLabel *m_titre_categories = nullptr;
    QLabel *m_titre_mois = nullptr;

    // Les deux QChartView, gardees en QWidget* (voir la note d'en-tete).
    QWidget *m_vue_categories = nullptr;
    QWidget *m_vue_mois = nullptr;

    Q_DISABLE_COPY(VueGraphiques)
};

#endif // VUE_GRAPHIQUES_H

#endif // CASHFLOOD_AVEC_GRAPHIQUES
