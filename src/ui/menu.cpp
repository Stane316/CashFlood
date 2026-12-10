// ----------------------------------------------------------------------------
// menu.cpp
// Role : implementation de menu.h.
// Module : M8-U, lots U-5 et U-6   Auteur : Stane   Date : 05/12/2026
// ----------------------------------------------------------------------------
#include "menu.h"

#include <QAction>
#include <QKeySequence>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>

#include "ui/icones.h"
#include "ui/theme.h"

namespace Menu
{
Actions construire(QMainWindow *fenetre)
{
    Actions actions;

    // Les raccourcis passent par les sequences STANDARD de Qt (QKeySequence::New, Save,
    // Quit, Delete, Refresh) : sur chaque systeme, c'est la touche que l'utilisateur attend.
    // Echap n'a pas de sequence standard : c'est la touche, point.
    actions.nouveau = new QAction(QObject::tr("&Nouveau"), fenetre);
    actions.nouveau->setShortcut(QKeySequence::New);
    actions.nouveau->setIcon(Icones::deux_etats(Icones::Nom::Ajouter, 16, Theme::textePrincipal(),
                                                Theme::textePrincipal()));
    actions.nouveau->setStatusTip(QObject::tr("Le geste principal de l'écran affiché"));

    actions.supprimer = new QAction(QObject::tr("&Supprimer"), fenetre);
    actions.supprimer->setShortcut(QKeySequence::Delete);
    actions.supprimer->setIcon(Icones::deux_etats(Icones::Nom::Supprimer, 16,
                                                  Theme::textePrincipal(),
                                                  Theme::textePrincipal()));
    actions.supprimer->setStatusTip(QObject::tr("Supprime la ligne sélectionnée"));

    actions.rafraichir = new QAction(QObject::tr("&Rafraîchir"), fenetre);
    actions.rafraichir->setShortcut(QKeySequence::Refresh);
    actions.rafraichir->setStatusTip(QObject::tr("Relit les données de l'écran"));

    actions.effacer_filtres = new QAction(QObject::tr("Effacer les &filtres"), fenetre);
    actions.effacer_filtres->setShortcut(QKeySequence(Qt::Key_Escape));
    actions.effacer_filtres->setStatusTip(QObject::tr("Revient à la liste complète"));

    actions.sauvegarder = new QAction(QObject::tr("&Sauvegarder la base…"), fenetre);
    actions.sauvegarder->setShortcut(QKeySequence::Save);
    actions.sauvegarder->setStatusTip(QObject::tr("Enregistre une copie de vos données"));

    actions.reinitialiser = new QAction(QObject::tr("&Réinitialiser les données…"), fenetre);
    actions.reinitialiser->setStatusTip(
        QObject::tr("Efface les comptes, les opérations, les budgets et les catégories"));

    // BO-2 (S10) : l'export CSV des operations affichees. Ctrl+E (« Exporter »), et le libelle
    // dit « affichées » : c'est ce que l'utilisateur voit a l'ecran, filtres compris, qui part
    // dans le fichier. Un export qui ignorerait le filtre serait un piege.
    actions.exporter = new QAction(QObject::tr("&Exporter les opérations affichées…"), fenetre);
    actions.exporter->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_E));
    actions.exporter->setStatusTip(
        QObject::tr("Enregistre les opérations affichées dans un fichier CSV"));

    actions.importer_csv = new QAction(QObject::tr("&Importer des transactions CSV…"), fenetre);
    actions.importer_csv->setStatusTip(
        QObject::tr("Vérifie un fichier CSV puis importe ses transactions"));

#ifdef CASHFLOOD_AVEC_PRINTSUPPORT
    actions.rapport_mensuel = new QAction(QObject::tr("Rapport mensuel (PDF)…"), fenetre);
#else
    actions.rapport_mensuel = new QAction(QObject::tr("Rapport mensuel imprimable (HTML)…"), fenetre);
#endif
    actions.rapport_mensuel->setObjectName(QStringLiteral("action_rapport_mensuel"));
    actions.rapport_mensuel->setStatusTip(QObject::tr("Crée un rapport de la période budgétaire"));

    actions.quitter = new QAction(QObject::tr("&Quitter"), fenetre);
    actions.quitter->setShortcut(QKeySequence::Quit);

    actions.charger_exemple = new QAction(QObject::tr("Charger un exemple…"), fenetre);
    actions.a_propos = new QAction(QObject::tr("À &propos de Ca$hfl00d"), fenetre);

    // BO-4 (10/12) : la bascule clair / sombre. L'action est COCHABLE : la coche dit l'etat,
    // et le libelle ne change pas (un libelle qui bascule d'un clic a l'autre ne se lit pas).
    // L'icone, elle, suit l'etat : soleil en clair, lune en sombre. Elle est posee par la
    // fenetre (elle seule sait dans quel mode on est), pas ici.
    actions.theme_sombre = new QAction(QObject::tr("Thème &sombre"), fenetre);
    actions.theme_sombre->setCheckable(true);
    actions.theme_sombre->setShortcut(QKeySequence(Qt::CTRL + Qt::SHIFT + Qt::Key_T));
    actions.theme_sombre->setStatusTip(
        QObject::tr("Passe l'application en thème sombre, ou revient au thème clair"));

    // Correctif 12 (10/12) : le menu « Affichage » est SUPPRIME. Depuis le correctif 11, la
    // bascule de theme est un interrupteur en haut a droite de la fenetre ; garder en plus
    // une entree de menu pour la meme chose, c'est deux endroits pour un seul reglage, et
    // un menu qui n'existe que pour une ligne. L'ACTION reste vivante (elle porte le
    // raccourci Ctrl+Maj+T et la coche que lit la fenetre), mais elle n'est plus dans aucun
    // menu : on l'attache a la fenetre pour que son raccourci continue de fonctionner.
    // Consequence a retenir pour la recette : la barre de menus passe de quatre a TROIS
    // menus (Fichier, Edition, Aide). Le compte de menus ne dit donc plus si le binaire est
    // a jour — le repere fiable est desormais l'interrupteur, en haut a droite.
    fenetre->addAction(actions.theme_sombre);

    // Le menu n'est pose qu'une fois : une barre de menus par fenetre, pas une par page.
    QMenu *fichier = fenetre->menuBar()->addMenu(QObject::tr("&Fichier"));
    fichier->addAction(actions.sauvegarder);
    fichier->addAction(actions.exporter);
    fichier->addAction(actions.importer_csv);
    fichier->addAction(actions.rapport_mensuel);
    fichier->addAction(actions.reinitialiser);
    fichier->addSeparator();
    fichier->addAction(actions.quitter);

    QMenu *edition = fenetre->menuBar()->addMenu(QObject::tr("&Édition"));
    actions.commandes = new QAction(QObject::tr("Commandes…"), fenetre);
    actions.commandes->setObjectName(QStringLiteral("action_palette_commandes"));
    actions.commandes->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_K));
    actions.commandes->setShortcutContext(Qt::WindowShortcut);
    edition->addAction(actions.commandes);
    edition->addSeparator();
    edition->addAction(actions.nouveau);
    edition->addAction(actions.supprimer);
    edition->addSeparator();
    edition->addAction(actions.rafraichir);
    edition->addAction(actions.effacer_filtres);

    QMenu *aide = fenetre->menuBar()->addMenu(QObject::tr("&Aide"));
    aide->addAction(actions.charger_exemple);
    aide->addAction(actions.a_propos);

    return actions;
}
} // namespace Menu
