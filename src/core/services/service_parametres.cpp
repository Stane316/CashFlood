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
// S05 : la preference d'apparence, en toutes lettres dans la base. En clair et non en
// chiffres : la colonne `valeur` est du texte, et « systeme » se relit dans un dump de la
// base sans avoir a consulter le code.
const QString CLE_COMPTES_DEMO = QStringLiteral("comptes_demo");
const QString CLE_PROFIL_DEMO = QStringLiteral("profil_demo");
const QString CLE_PREMIER_LANCEMENT_FAIT = QStringLiteral("premier_lancement_fait");
const QString CLE_PREFERENCE_THEME = QStringLiteral("preference_theme");
const QString PREFERENCE_SYSTEME = QStringLiteral("systeme");
const QString PREFERENCE_CLAIR = QStringLiteral("clair");
const QString PREFERENCE_SOMBRE = QStringLiteral("sombre");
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

ServiceParametres::PreferenceTheme ServiceParametres::preference_theme() const
{
    const QString texte = m_depot->valeur(CLE_PREFERENCE_THEME);
    if (texte == PREFERENCE_SYSTEME) {
        return PreferenceTheme::Systeme;
    }
    if (texte == PREFERENCE_SOMBRE) {
        return PreferenceTheme::Sombre;
    }
    if (texte == PREFERENCE_CLAIR) {
        return PreferenceTheme::Clair;
    }

    // Cle absente : base ecrite avant le sprint 05. La preference se DEDUIT du mode
    // enregistre, donc personne ne voit son apparence changer en installant cette version.
    // Une valeur illisible suit le meme chemin, puisque mode_affichage() rend deja 0 ou 1.
    return mode_affichage() == MODE_SOMBRE ? PreferenceTheme::Sombre : PreferenceTheme::Clair;
}

Resultat ServiceParametres::definir_preference_theme(PreferenceTheme preference)
{
    QString texte;
    switch (preference) {
    case PreferenceTheme::Systeme: texte = PREFERENCE_SYSTEME; break;
    case PreferenceTheme::Clair:   texte = PREFERENCE_CLAIR;   break;
    case PreferenceTheme::Sombre:  texte = PREFERENCE_SOMBRE;  break;
    default:
        return Resultat::erreur(tr("Préférence d'apparence inconnue."));
    }

    if (!m_depot->definir(CLE_PREFERENCE_THEME, texte)) {
        return Resultat::erreur(tr("Impossible d'enregistrer le réglage."));
    }

    // Une preference EXPLICITE met aussi le mode applique d'accord avec elle : qui ne lit que
    // mode_affichage() (une version precedente, un dump, les tests du BO-4) voit la meme
    // chose que l'ecran. En mode « systeme », mode_affichage garde la derniere valeur
    // appliquee : c'est la fenetre qui l'ecrit quand le systeme change de camp.
    if (preference == PreferenceTheme::Clair || preference == PreferenceTheme::Sombre) {
        m_depot->definir(CLE_MODE_AFFICHAGE,
                         QString::number(preference == PreferenceTheme::Sombre ? MODE_SOMBRE
                                                                              : MODE_CLAIR));
    }

    emit parametres_modifies();
    return Resultat::ok();
}

// Valeurs : clé absente ou « 0 » = jamais terminé ; « 1 » = terminé ;
// « reinitialise » = parcours explicitement réactivé par l'effacement transactionnel.
// Toute valeur autre que « 1 » laisse l'accueil disponible sous les gardes de données.
bool ServiceParametres::premier_lancement_fait() const
{
    return m_depot && m_depot->valeur(CLE_PREMIER_LANCEMENT_FAIT) == QStringLiteral("1");
}

Resultat ServiceParametres::definir_premier_lancement_fait(bool fait)
{
    if (!m_depot || !m_depot->definir(CLE_PREMIER_LANCEMENT_FAIT, fait ? QStringLiteral("1") : QStringLiteral("0"))) {
        return Resultat::erreur(tr("Impossible d'enregistrer le réglage."));
    }
    emit parametres_modifies();
    return Resultat::ok();
}

QString ServiceParametres::profil_demo() const
{
    return m_depot ? m_depot->valeur(CLE_PROFIL_DEMO) : QString();
}

Resultat ServiceParametres::definir_profil_demo(const QString &profil)
{
    if (!m_depot || !m_depot->definir(CLE_PROFIL_DEMO, profil)) {
        return Resultat::erreur(tr("Impossible d'enregistrer le profil de démonstration."));
    }
    emit parametres_modifies();
    return Resultat::ok();
}

QString ServiceParametres::comptes_demo() const
{
    return m_depot ? m_depot->valeur(CLE_COMPTES_DEMO) : QString();
}

Resultat ServiceParametres::definir_comptes_demo(const QString &identifiants)
{
    if (!m_depot || !m_depot->definir(CLE_COMPTES_DEMO, identifiants)) {
        return Resultat::erreur(tr("Impossible d'enregistrer les comptes de démonstration."));
    }
    emit parametres_modifies();
    return Resultat::ok();
}
