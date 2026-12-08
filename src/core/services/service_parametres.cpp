// ----------------------------------------------------------------------------
// service_parametres.cpp
// Rôle    : règle « le jour de début est entre 1 et 28 » et lecture tolérante (M5, étape R2).
// Module  : M5 (budgets et réglages)   Auteur : Stane   Date : 01/12/2026
// ----------------------------------------------------------------------------
#include "service_parametres.h"

#include "core/donnees/depot_parametre.h"

namespace {
// Nom du reglage dans la table "parametres". Constante unique : une faute de frappe dans
// une chaine repetee creerait un second reglage sans erreur de compilation.
const QString CLE_JOUR_DEBUT_MOIS = QStringLiteral("jour_debut_mois");
// BO-4 : le mode d'affichage. Meme regle qu'au-dessus — une seule constante, une seule cle.
const QString CLE_MODE_AFFICHAGE = QStringLiteral("mode_affichage");
}

ServiceParametres::ServiceParametres(DepotParametre *depot, QObject *parent)
    : QObject(parent)
    , m_depot(depot)
{
}

int ServiceParametres::jour_debut_mois() const
{
    const QString texte = m_depot->valeur(CLE_JOUR_DEBUT_MOIS);
    bool convertible = false;
    const int jour = texte.toInt(&convertible);
    if (!convertible || jour < JOUR_DEBUT_MIN || jour > JOUR_DEBUT_MAX) {
        return JOUR_DEBUT_MIN;
    }
    return jour;
}

Resultat ServiceParametres::definir_jour_debut_mois(int jour)
{
    if (jour < JOUR_DEBUT_MIN || jour > JOUR_DEBUT_MAX) {
        return Resultat::erreur(tr("Le jour de début du mois doit être compris entre %1 et %2.")
                                    .arg(JOUR_DEBUT_MIN).arg(JOUR_DEBUT_MAX));
    }
    if (!m_depot->definir(CLE_JOUR_DEBUT_MOIS, QString::number(jour))) {
        return Resultat::erreur(tr("Impossible d'enregistrer le réglage."));
    }

    emit parametres_modifies();
    return Resultat::ok();
}

int ServiceParametres::mode_affichage() const
{
    const QString texte = m_depot->valeur(CLE_MODE_AFFICHAGE);
    bool convertible = false;
    const int mode = texte.toInt(&convertible);
    // Toute autre valeur que 1 est le mode clair : on ne devine pas, on retombe sur le
    // defaut du produit (mesure du 10/12 : une cle absente rend une chaine vide).
    if (!convertible || mode != MODE_SOMBRE) {
        return MODE_CLAIR;
    }
    return MODE_SOMBRE;
}

Resultat ServiceParametres::definir_mode_affichage(int mode)
{
    if (mode != MODE_CLAIR && mode != MODE_SOMBRE) {
        return Resultat::erreur(tr("Mode d'affichage inconnu."));
    }
    if (!m_depot->definir(CLE_MODE_AFFICHAGE, QString::number(mode))) {
        return Resultat::erreur(tr("Impossible d'enregistrer le réglage."));
    }

    emit parametres_modifies();
    return Resultat::ok();
}
