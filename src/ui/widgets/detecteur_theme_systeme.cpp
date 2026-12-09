// ----------------------------------------------------------------------------
// detecteur_theme_systeme.cpp
// Rôle    : implementation de detecteur_theme_systeme.h.
// Module  : UI / widgets (sprint 05)   Auteur : Stane   Date : 10/12/2026
// ----------------------------------------------------------------------------
#include "ui/widgets/detecteur_theme_systeme.h"

#include <QSettings>
#include <QTimer>
#include <QVariant>

namespace
{
// La clé publiée par Windows. Écrite une seule fois : une faute de frappe dans une chaîne
// recopiée donnerait « pas de détection » sans la moindre erreur de compilation.
const char *const CLE_REGISTRE =
    "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";
const char *const VALEUR_APPLICATIONS = "AppsUseLightTheme";

// Deux secondes : un basculement dans Windows se voit presque tout de suite, et la lecture
// ne coûte rien. Plus court ne servirait à rien (personne ne bascule son système toutes les
// secondes) ; plus long ferait douter que le mode « système » fonctionne.
const int INTERVALLE_MS = 2000;
} // namespace

DetecteurThemeSysteme::DetecteurThemeSysteme(QObject *parent)
    : QObject(parent)
    , m_minuteur(new QTimer(this))
{
    m_minuteur->setInterval(INTERVALLE_MS);
    connect(m_minuteur, &QTimer::timeout, this, [this]() { interroger(true); });

    // Une première lecture AVANT de démarrer le minuteur : la fenêtre veut connaître le
    // mode système au moment où elle se construit, pas deux secondes plus tard.
    interroger(false);
    m_minuteur->start();
}

void DetecteurThemeSysteme::interroger(bool annoncer)
{
    // QSettings en format natif : sur Windows c'est le registre, ailleurs c'est un fichier
    // ini qui n'existe pas. Dans les deux cas, la lecture ne plante pas et rend une valeur
    // invalide quand la clé est absente — c'est exactement ce qu'on veut pour « pas de
    // détection possible sur cette machine ».
    const QSettings registre(QString::fromLatin1(CLE_REGISTRE), QSettings::NativeFormat);
    const QVariant valeur = registre.value(QString::fromLatin1(VALEUR_APPLICATIONS));

    if (!valeur.isValid()) {
        // Aucune clé : on garde l'état précédent, mais on ne prétend pas détecter.
        m_disponible = false;
        m_sombre = false;
        return;
    }

    // 0 = sombre, 1 (ou toute autre valeur) = clair : la convention de Windows, et le même
    // choix que ServiceParametres::mode_affichage(), qui ne devine pas non plus.
    bool convertible = false;
    const int nombre = valeur.toInt(&convertible);
    if (!convertible) {
        m_disponible = false;
        m_sombre = false;
        return;
    }

    const bool sombre = (nombre == 0);
    const bool changement = (sombre != m_sombre) || !m_disponible;
    m_disponible = true;
    m_sombre = sombre;

    // On n'annonce que ce qui change : le minuteur repasse toutes les deux secondes, et une
    // fenêtre qui recevrait un signal à chaque passage réappellerait Theme::appliquer() pour
    // rien — donc reconstruirait la feuille de style de toute l'application 30 fois par
    // minute. Mesuré : c'est visible à l'œil sur un défilement (saccades).
    if (annoncer && changement) {
        emit mode_systeme_change(m_sombre);
    }
}
