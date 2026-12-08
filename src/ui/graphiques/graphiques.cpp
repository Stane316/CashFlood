// ----------------------------------------------------------------------------
// graphiques.cpp
// Rôle    : implementation de graphiques.h : les deux versions de la porte.
// Module  : BO-1 (graphiques sous garde)   Auteur : Stane   Date : 08/12/2026
//
// TOUT le corps de ce fichier est sous #ifdef, y compris les #include de QtCharts :
// sans le module, il ne reste qu'une fonction qui rend false, une qui rend le texte
// de repli, et une qui rend nullptr. C'est ce qui permet a ui.pri de compiler ce
// fichier dans les deux configurations sans jamais demander QtCharts.
// ----------------------------------------------------------------------------
#include "ui/graphiques/graphiques.h"

#ifdef CASHFLOOD_AVEC_GRAPHIQUES

#include <QWidget>

#include "ui/graphiques/vue_graphiques.h"

namespace Graphiques
{
bool disponibles()
{
    return true;
}

QString message_indisponible()
{
    // Sans le module, cette ligne n'est jamais lue : la page affiche les graphiques.
    return QString();
}

QWidget *creer_vue(ServiceBudget *service, QWidget *parent)
{
    return new VueGraphiques(service, parent);
}

void rafraichir(QWidget *vue)
{
    // qobject_cast : si l'appelant confie autre chose qu'une VueGraphiques, on ne fait
    // rien plutot que de casser. Le type n'est connu que dans cette branche du #ifdef.
    if (VueGraphiques *graphiques = qobject_cast<VueGraphiques *>(vue)) {
        graphiques->rafraichir();
    }
}
} // namespace Graphiques

#else // sans Qt Charts

#include <QWidget>

namespace Graphiques
{
bool disponibles()
{
    return false;
}

QString message_indisponible()
{
    // Le texte est ecrit ici, une seule fois, et le test l'exige non vide : une ligne
    // de repli vide laisserait l'utilisateur devant une zone blanche sans explication.
    return QStringLiteral(
        "Les graphiques ne sont pas disponibles : cette installation de Qt n'a pas le "
        "module Charts. Le tableau de bord fonctionne sans eux ; demandez a votre "
        "administrateur d'installer Qt Charts pour les afficher.");
}

QWidget *creer_vue(ServiceBudget *service, QWidget *parent)
{
    Q_UNUSED(service)
    Q_UNUSED(parent)
    return nullptr;
}

void rafraichir(QWidget *vue)
{
    // Sans le module, aucune vue n'existe : il n'y a rien a rafraichir.
    Q_UNUSED(vue)
}
} // namespace Graphiques

#endif // CASHFLOOD_AVEC_GRAPHIQUES
