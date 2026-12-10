// ----------------------------------------------------------------------------
// graphiques.h
// Rôle    : la seule porte d'entree vers les graphiques du tableau de bord.
// Module  : BO-1 (graphiques sous garde)   Exigence : R-2 du Dossier 01.
// Auteur  : Stane                          Date : 08/12/2026
//
// Pourquoi cette petite porte plutot que des #ifdef partout : la page du tableau
// de bord doit compiler dans LES DEUX configurations, et ne doit pas connaitre
// QtCharts. Elle appelle ces trois fonctions, ecrites deux fois (une par
// configuration) dans graphiques.cpp.
//
// Sans le module, disponibles() rend false, creer_vue() rend nullptr et
// message_indisponible() fournit la ligne que la page affiche a la place.
// ----------------------------------------------------------------------------
#ifndef GRAPHIQUES_H
#define GRAPHIQUES_H

#include <QString>

#include <QDate>
#include <QImage>
#include <QSize>

class QWidget;
class ServiceBudget;

namespace Graphiques
{
// Vrai quand le projet a ete configure avec Qt Charts (CASHFLOOD_AVEC_GRAPHIQUES).
bool disponibles();

// La ligne affichee a la place des graphiques : elle dit POURQUOI ils sont absents
// et ce que le produit sait faire sans eux. Le texte est en francais accentue.
QString message_indisponible();

// Le widget des deux graphiques, ou nullptr quand le module n'est pas la.
// `service` est preté, jamais possede ; `parent` suit la regle des autres pages.
QWidget *creer_vue(ServiceBudget *service, QWidget *parent);

// Demande a la vue de relire ses donnees. Sans effet si `vue` est nulle : la page du
// tableau de bord appelle ceci a chaque rafraichissement, sans savoir si les graphiques
// existent — c'est justement ce que cette porte evite de lui faire savoir.
void rafraichir(QWidget *vue);

// Rend à taille fixe le camembert du cycle demandé dans une vue temporaire, sans dépendre
// de la taille ou de la visibilité du tableau de bord. Image nulle sans Qt Charts.
QImage capturer_categories(ServiceBudget *service, const QDate &date, const QSize &taille);
}

#endif // GRAPHIQUES_H
