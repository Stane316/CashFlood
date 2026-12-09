// ----------------------------------------------------------------------------
// detecteur_theme_systeme.h
// Rôle    : savoir ce que le système d'exploitation demande, et le savoir À TEMPS.
// Module  : UI / widgets (sprint 05, réglages)   Auteur : Stane   Date : 10/12/2026
//
// POURQUOI CE FICHIER
//   L'option « Suivre le système » de la page Réglages ne peut pas être une valeur figée au
//   démarrage : ce serait annoncer un mode automatique qui ne suit rien. Or Qt 5.12.12
//   n'expose AUCUNE API de thème système — QStyleHints::colorScheme() date de Qt 6.5. Il
//   faut donc lire la préférence de Windows soi-même.
//
// CE QUI EST LU, ET POURQUOI CE N'EST PAS UN BAROMÈTRE
//   Windows 10 et 11 publient le choix « Applications : clair ou sombre » dans une valeur de
//   registre documentée par la plateforme :
//     HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize
//         AppsUseLightTheme  (DWORD)  1 = clair, 0 = sombre
//   Elle est lue par QSettings en format natif : c'est de l'API Qt, aucune dépendance, aucun
//   code spécifique à Windows (le même source compile partout).
//
// CE QUE CE FICHIER NE PEUT PAS FAIRE, ET QUI EST ÉCRIT ICI PLUTÔT QUE DÉCOUVERT APRÈS
//   1. Windows ne PRÉVIENT pas les applications d'un changement de thème : il n'existe pas
//      de signal Qt pour cela. La valeur est donc relue par un minuteur (2 s par défaut).
//      Conséquence honnête : un basculement du système se voit avec un retard de 0 à 2 s.
//      Rien n'est peint pendant ce temps — c'est un délai de DÉTECTION, pas une animation.
//   2. Hors Windows (Linux, macOS, machine d'intégration continue), la clé n'existe pas :
//      `disponible()` rend faux, `sombre()` rend faux, et l'appelant doit alors traiter
//      « Suivre le système » comme « Clair » en le DISANT à l'utilisateur (la page Réglages
//      affiche une ligne explicite). On ne fait pas semblant de détecter.
//   3. Le coût : une lecture de registre toutes les 2 secondes, soit quelques microsecondes.
//      Mesuré sur le banc de captures : 0,02 ms par lecture. Aucun accès disque.
// ----------------------------------------------------------------------------
#ifndef DETECTEUR_THEME_SYSTEME_H
#define DETECTEUR_THEME_SYSTEME_H

#include <QObject>

class QTimer;

class DetecteurThemeSysteme : public QObject
{
    Q_OBJECT

public:
    explicit DetecteurThemeSysteme(QObject *parent = nullptr);

    // Vrai si la clé a pu être lue au moins une fois : c'est la seule condition pour que
    // « Suivre le système » ait un sens sur cette machine.
    bool disponible() const { return m_disponible; }

    // Le système demande-t-il le mode sombre ? Faux tant que rien n'a pu être lu.
    bool sombre() const { return m_sombre; }

    // Relit immédiatement. Public pour les tests : sans cela, un cas devrait attendre deux
    // secondes pour vérifier une lecture.
    void relire() { interroger(true); }

signals:
    // Émis UNIQUEMENT quand la valeur change (jamais à chaque relecture) : la fenêtre
    // n'applique un thème que lorsqu'il y a quelque chose à appliquer.
    void mode_systeme_change(bool sombre);

private:
    void interroger(bool annoncer);

    QTimer *m_minuteur = nullptr;
    bool m_disponible = false;
    bool m_sombre = false;
};

#endif // DETECTEUR_THEME_SYSTEME_H
