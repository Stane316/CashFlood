#include "gestionnaire_base.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>
#include <QtDebug>

namespace {

// Version du schema que ce code sait creer (stockee dans PRAGMA user_version).
const int VERSION_SCHEMA_ACTUELLE = 1;

// Une entree par ordre SQL : QSqlQuery refuse plusieurs ordres dans un seul exec().
QStringList ordres_schema_v1()
{
    return QStringList()
        << QStringLiteral(
            "CREATE TABLE comptes ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  nom TEXT NOT NULL UNIQUE COLLATE NOCASE,"
            "  solde_initial INTEGER NOT NULL DEFAULT 0,"
            "  ordre INTEGER NOT NULL,"
            "  cree_le TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)")
        << QStringLiteral(
            "CREATE TABLE categories ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  nom TEXT NOT NULL UNIQUE COLLATE NOCASE,"
            "  est_systeme INTEGER NOT NULL DEFAULT 0 CHECK (est_systeme IN (0, 1)),"
            "  couleur TEXT NOT NULL DEFAULT '')")
        << QStringLiteral(
            "CREATE TABLE transactions ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  compte_id INTEGER NOT NULL REFERENCES comptes(id) ON DELETE CASCADE,"
            "  categorie_id INTEGER NOT NULL REFERENCES categories(id) ON DELETE RESTRICT,"
            "  type TEXT NOT NULL CHECK (type IN ('revenu', 'depense')),"
            "  montant INTEGER NOT NULL CHECK (montant > 0),"
            "  date_operation TEXT NOT NULL,"
            "  description TEXT NOT NULL DEFAULT '',"
            "  cree_le TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,"
            "  modifie_le TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)")
        << QStringLiteral(
            "CREATE TABLE budgets ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  nom TEXT NOT NULL,"
            "  plafond INTEGER NOT NULL CHECK (plafond > 0),"
            "  cree_le TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)")
        << QStringLiteral(
            "CREATE TABLE budget_categories ("
            "  budget_id INTEGER NOT NULL REFERENCES budgets(id) ON DELETE CASCADE,"
            "  categorie_id INTEGER NOT NULL REFERENCES categories(id) ON DELETE CASCADE,"
            "  PRIMARY KEY (budget_id, categorie_id))")
        << QStringLiteral(
            "CREATE TABLE parametres ("
            "  cle TEXT PRIMARY KEY,"
            "  valeur TEXT NOT NULL)")
        << QStringLiteral("CREATE INDEX idx_transactions_date ON transactions(date_operation)")
        << QStringLiteral("CREATE INDEX idx_transactions_compte ON transactions(compte_id)")
        << QStringLiteral("CREATE INDEX idx_transactions_categorie ON transactions(categorie_id)")
        << QStringLiteral("CREATE INDEX idx_budget_categories_categorie ON budget_categories(categorie_id)");
}

// Noms des categories creees au premier lancement (decision PQ-5). "Divers" est la derniere.
QStringList categories_par_defaut()
{
    return QStringList()
        << QStringLiteral("Alimentation")  << QStringLiteral("Transport")
        << QStringLiteral("Logement")      << QStringLiteral("Santé")
        << QStringLiteral("Loisirs")       << QStringLiteral("Éducation")
        << QStringLiteral("Communication") << QStringLiteral("Revenus")
        << QStringLiteral("Divers");
}

const QString NOM_CATEGORIE_SYSTEME = QStringLiteral("Divers");

} // namespace

GestionnaireBase::GestionnaireBase()
{
    // Un nom de connexion unique par instance : deux connexions de meme nom se detruisent
    // mutuellement (la premiere cesse de fonctionner). Le compteur statique evite ce piege.
    static int compteur_instances = 0;
    ++compteur_instances;
    m_nom_connexion = QStringLiteral("cashflood_%1").arg(compteur_instances);
}

GestionnaireBase::~GestionnaireBase()
{
    fermer();
}

Resultat GestionnaireBase::ouvrir(const QString &chemin)
{
    if (m_base.isOpen())
        return Resultat::erreur(tr("La base de données est déjà ouverte."));

    m_base = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_nom_connexion);
    m_base.setDatabaseName(chemin);

    if (!m_base.open()) {
        const QString detail = m_base.lastError().text();
        qWarning() << "Ouverture de la base impossible :" << detail;
        fermer();
        return Resultat::erreur(tr("Impossible d'ouvrir la base de données : %1").arg(detail));
    }

    // preparer_base() ne laisse aucune QSqlQuery vivante en sortie : fermer() peut donc etre
    // appele ici sans risquer l'avertissement "connection still in use" de Qt.
    const Resultat preparation = preparer_base();
    if (!preparation.est_succes()) {
        fermer();
        return preparation;
    }

    return Resultat::ok();
}

Resultat GestionnaireBase::preparer_base()
{
    {
        // Les cles etrangeres sont DESACTIVEES par defaut dans SQLite, a chaque ouverture, et
        // l'ordre est sans effet a l'interieur d'une transaction : on le donne donc ici, avant tout.
        QSqlQuery pragma(m_base);
        if (!pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON"))) {
            const QString detail = pragma.lastError().text();
            qWarning() << "Activation des cles etrangeres impossible :" << detail;
            return Resultat::erreur(tr("Impossible de préparer la base de données : %1").arg(detail));
        }
    }

    // 0 = base neuve ; 1 et plus = schema deja en place. Une valeur negative signifie que la
    // lecture a echoue : ce n'est PAS une base neuve. Confondre les deux ferait recreer un schema
    // par-dessus une base existante et masquerait l'erreur reelle (Dossier 02, 4.6).
    const int version = version_schema();
    if (version < 0)
        return Resultat::erreur(tr("Impossible de lire la version du schéma de la base de données."));

    // Base deja prete : on ne recree RIEN, sinon chaque lancement tenterait de recreer les tables.
    if (version < VERSION_SCHEMA_ACTUELLE)
        return creer_schema_v1();

    return Resultat::ok();
}

void GestionnaireBase::fermer()
{
    if (m_base.isOpen())
        m_base.close();

    // On vide NOTRE copie avant de retirer la connexion : tant qu'une copie de QSqlDatabase
    // vit, Qt avertit "connection still in use".
    m_base = QSqlDatabase();

    if (QSqlDatabase::contains(m_nom_connexion))
        QSqlDatabase::removeDatabase(m_nom_connexion);
}

QSqlDatabase GestionnaireBase::base() const
{
    return m_base;
}

bool GestionnaireBase::commencer()
{
    return m_base.transaction();
}

bool GestionnaireBase::valider()
{
    return m_base.commit();
}

bool GestionnaireBase::annuler()
{
    return m_base.rollback();
}

int GestionnaireBase::version_schema() const
{
    QSqlQuery requete(m_base);
    if (!requete.exec(QStringLiteral("PRAGMA user_version")) || !requete.next())
        return -1;
    return requete.value(0).toInt();
}

Resultat GestionnaireBase::creer_schema_v1()
{
    // Une seule transaction autour de TOUT : une erreur au milieu ne laisse jamais une base
    // a moitie creee, impossible a rouvrir proprement.
    if (!commencer())
        return Resultat::erreur(tr("Impossible de démarrer la création de la base."));

    QSqlQuery requete(m_base);
    const QStringList ordres = ordres_schema_v1();
    for (const QString &ordre : ordres) {
        if (!requete.exec(ordre)) {
            const QString detail = requete.lastError().text();
            qWarning() << "Creation du schema impossible :" << detail << "|" << ordre;
            requete.finish();
            annuler();
            return Resultat::erreur(tr("Impossible de créer la base de données : %1").arg(detail));
        }
    }

    const Resultat categories = inserer_categories_par_defaut();
    if (!categories.est_succes()) {
        requete.finish();
        annuler();
        return categories;
    }

    // PRAGMA n'accepte pas de valeur liee (?) : le nombre vient d'une constante du code,
    // jamais d'une saisie, donc la concatenation est sans risque ici.
    if (!requete.exec(QStringLiteral("PRAGMA user_version = %1").arg(VERSION_SCHEMA_ACTUELLE))) {
        const QString detail = requete.lastError().text();
        qWarning() << "Ecriture de la version impossible :" << detail;
        requete.finish();
        annuler();
        return Resultat::erreur(tr("Impossible de créer la base de données : %1").arg(detail));
    }

    requete.finish();

    if (!valider()) {
        annuler();
        return Resultat::erreur(tr("Impossible de terminer la création de la base de données."));
    }

    return Resultat::ok();
}

Resultat GestionnaireBase::inserer_categories_par_defaut()
{
    // Une seule fonction pour l'ouverture ET la reinitialisation : sinon deux listes a tenir
    // a jour. Elle n'ouvre pas de transaction : c'est l'appelant qui groupe (R-TX).
    QSqlQuery requete(m_base);
    if (!requete.prepare(QStringLiteral("INSERT INTO categories (nom, est_systeme) VALUES (?, ?)")))
        return Resultat::erreur(tr("Impossible de préparer les catégories : %1")
                                    .arg(requete.lastError().text()));

    const QStringList noms = categories_par_defaut();
    for (const QString &nom : noms) {
        requete.addBindValue(nom);
        requete.addBindValue(nom == NOM_CATEGORIE_SYSTEME ? 1 : 0);
        if (!requete.exec()) {
            const QString detail = requete.lastError().text();
            qWarning() << "Insertion de categorie impossible :" << detail;
            return Resultat::erreur(tr("Impossible de créer les catégories : %1").arg(detail));
        }
    }

    return Resultat::ok();
}

Resultat GestionnaireBase::vider_donnees()
{
    if (!commencer())
        return Resultat::erreur(tr("Impossible de démarrer la réinitialisation."));

    // Ordre impose par les cles etrangeres : supprimer les categories AVANT les transactions
    // violerait la contrainte RESTRICT. "parametres" n'est volontairement pas touchee.
    const QStringList ordres = QStringList()
        << QStringLiteral("DELETE FROM transactions")
        << QStringLiteral("DELETE FROM budget_categories")
        << QStringLiteral("DELETE FROM budgets")
        << QStringLiteral("DELETE FROM comptes")
        << QStringLiteral("DELETE FROM categories");

    QSqlQuery requete(m_base);
    for (const QString &ordre : ordres) {
        if (!requete.exec(ordre)) {
            const QString detail = requete.lastError().text();
            qWarning() << "Reinitialisation impossible :" << detail << "|" << ordre;
            requete.finish();
            annuler();
            return Resultat::erreur(tr("Impossible de réinitialiser les données : %1").arg(detail));
        }
    }
    requete.finish();

    const Resultat categories = inserer_categories_par_defaut();
    if (!categories.est_succes()) {
        annuler();
        return categories;
    }

    if (!valider()) {
        annuler();
        return Resultat::erreur(tr("Impossible de terminer la réinitialisation."));
    }

    return Resultat::ok();
}
