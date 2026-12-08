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
// S11a : la vue existe, l'onglet apparait, la place des deux graphiques est posee.
// S11b : les deux series sont dessinees ici, avec les agregats du service.
// ----------------------------------------------------------------------------
#ifdef CASHFLOOD_AVEC_GRAPHIQUES

#ifndef VUE_GRAPHIQUES_H
#define VUE_GRAPHIQUES_H

#include <QWidget>

class QLabel;
class ServiceBudget;

class VueGraphiques : public QWidget
{
    Q_OBJECT

public:
    // Le service est preté, jamais possede : meme regle que les autres pages.
    explicit VueGraphiques(ServiceBudget *service, QWidget *parent = nullptr);

    // Relit les donnees et redessine. Publique pour la fenetre (apres une remise a
    // zero) et pour la mesure, comme PageTableauDeBord::rafraichir().
    void rafraichir();

private:
    void construire_interface();

    ServiceBudget *m_service;

    QLabel *m_texte_etat = nullptr;

    Q_DISABLE_COPY(VueGraphiques)
};

#endif // VUE_GRAPHIQUES_H

#endif // CASHFLOOD_AVEC_GRAPHIQUES
