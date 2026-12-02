#include "gestionnaire_base.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>
#include <QtDebug>

namespace {

// Version du schema que ce code sait creer (stockee dans PRAGMA user_version).
const int VERSION_SCHEMA_ACTUELLE = 2;

// Une seule definition de la table « transactions » : le schema neuf et la migration v1 -> v2
// s'en servent. Sans cela, les deux versions du schema divergeraient a la premiere retouche.
// Le nom de la table est un parametre : la migration construit d'abord une table voisine, car
// SQLite ne sait pas ajouter une contrainte a une table existante.
QString ordre_creation_transactions(const QString &nom_table)
{
    return QStringLiteral(
               "CREATE TABLE %1 ("
               "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
               "  compte_id INTEGER NOT NULL REFERENCES comptes(id) ON DELETE CASCADE,"
               "  categorie_id INTEGER NOT NULL REFERENCES categories(id) ON DELETE RESTRICT,"
               "  type TEXT NOT NULL CHECK (type IN ('revenu', 'depense')),"
               "  montant INTEGER NOT NULL CHECK (montant > 0),"
               // Schema v2 : la date doit etre ecrite AAAA-MM-JJ ET exister dans le calendrier.
               // Sans cette contrainte, une chaine vide ou « 2026-13-45 » entrait dans la base et
               // rendait la transaction invisible aux filtres de periode, sans aucune erreur
               // (defaut M4-1).
               "  date_operation TEXT NOT NULL CHECK ("
               "      date_operation GLOB '[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]'"
               "      AND date(date_operation) IS NOT NULL),"
               "  description TEXT NOT NULL DEFAULT '',"
               "  cree_le TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,"
               "  modifie_le TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)")
        .arg(nom_table);
}

// Une entree par ordre SQL : QSqlQuery refuse plusieurs ordres dans un seul exec().
QStringList ordres_schema()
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
        << ordre_creation_transactions(QStringLiteral("transactions"))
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

    // Base neuve : on cree directement le schema de la version actuelle.
    if (version == 0)
        return creer_schema();

    // Base d'une version anterieure : on la met a niveau, on ne la recree pas (les donnees de
    // l'utilisateur sont dedans).
    if (version == 1)
        return migrer_v1_vers_v2();

    // Base plus recente que ce code (l'utilisateur a lance une version suivante puis est revenu
    // en arriere) : on refuse plutot que de lire un schema qu'on ne connait pas.
    if (version > VERSION_SCHEMA_ACTUELLE) {
        return Resultat::erreur(tr("Cette base de données a été créée par une version plus récente "
                                   "de l'application (schéma %1). Installez la version "
                                   "correspondante.")
                                    .arg(version));
    }

    // Base deja prete : on ne recree RIEN, sinon chaque lancement tenterait de recreer les tables.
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

Resultat GestionnaireBase::creer_schema()
{
    // Une seule transaction autour de TOUT : une erreur au milieu ne laisse jamais une base
    // a moitie creee, impossible a rouvrir proprement.
    if (!commencer())
        return Resultat::erreur(tr("Impossible de démarrer la création de la base."));

    QSqlQuery requete(m_base);
    const QStringList ordres = ordres_schema();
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

Resultat GestionnaireBase::migrer_v1_vers_v2()
{
    // La seule difference entre v1 et v2 est la contrainte CHECK sur transactions.date_operation.
    // SQLite ne sait pas ajouter une contrainte a une table existante : on reconstruit la table
    // (table voisine, copie, suppression, renommage).
    //
    // D'abord, on verifie qu'aucune ligne n'a une date inexploitable : elle ne pourrait pas
    // entrer dans la table v2. On refuse la migration plutot que de supprimer des donnees
    // financieres en silence ; c'est a l'utilisateur (ou a la reinitialisation, M7) de trancher.
    {
        QSqlQuery controle(m_base);
        if (!controle.exec(QStringLiteral(
                "SELECT COUNT(*) FROM transactions "
                "WHERE NOT (date_operation GLOB '[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]' "
                "AND date(date_operation) IS NOT NULL)"))) {
            const QString detail = controle.lastError().text();
            qWarning() << "Lecture des dates invalides impossible :" << detail;
            return Resultat::erreur(tr("Impossible de mettre la base à niveau : %1").arg(detail));
        }
        if (controle.next() && controle.value(0).toInt() > 0) {
            const int nombre = controle.value(0).toInt();
            qWarning() << "Mise a niveau refusee :" << nombre << "transaction(s) sans date valide";
            return Resultat::erreur(tr("La base contient %1 transaction(s) sans date valide. "
                                       "Corrigez-les, ou utilisez la réinitialisation des "
                                       "données, avant d'ouvrir l'application.")
                                        .arg(nombre));
        }
    }

    // Les cles etrangeres doivent etre coupees AVANT la transaction : la consigne est sans effet
    // a l'interieur d'une transaction. La table reconstruite garde ses REFERENCES ; on les remet
    // donc en service a la sortie, quel que soit le chemin pris.
    {
        QSqlQuery pause(m_base);
        if (!pause.exec(QStringLiteral("PRAGMA foreign_keys = OFF"))) {
            const QString detail = pause.lastError().text();
            qWarning() << "Suspension des cles etrangeres impossible :" << detail;
            return Resultat::erreur(tr("Impossible de mettre la base à niveau : %1").arg(detail));
        }
    }

    const auto reactiver_cles = [this]() {
        QSqlQuery reprise(m_base);
        reprise.exec(QStringLiteral("PRAGMA foreign_keys = ON"));
    };

    if (!commencer()) {
        reactiver_cles();
        return Resultat::erreur(tr("Impossible de démarrer la mise à niveau de la base."));
    }

    QSqlQuery requete(m_base);
    const QStringList ordres = QStringList()
        << ordre_creation_transactions(QStringLiteral("transactions_v2"))
        << QStringLiteral("INSERT INTO transactions_v2 "
                          "(id, compte_id, categorie_id, type, montant, date_operation, "
                          " description, cree_le, modifie_le) "
                          "SELECT id, compte_id, categorie_id, type, montant, date_operation, "
                          "       description, cree_le, modifie_le FROM transactions")
        << QStringLiteral("DROP TABLE transactions")
        << QStringLiteral("ALTER TABLE transactions_v2 RENAME TO transactions")
        << QStringLiteral("CREATE INDEX idx_transactions_date ON transactions(date_operation)")
        << QStringLiteral("CREATE INDEX idx_transactions_compte ON transactions(compte_id)")
        << QStringLiteral("CREATE INDEX idx_transactions_categorie ON transactions(categorie_id)")
        // PRAGMA n'accepte pas de valeur liee : le nombre vient du code, jamais d'une saisie.
        << QStringLiteral("PRAGMA user_version = %1").arg(VERSION_SCHEMA_ACTUELLE);

    for (const QString &ordre : ordres) {
        if (!requete.exec(ordre)) {
            const QString detail = requete.lastError().text();
            qWarning() << "Mise a niveau impossible :" << detail << "|" << ordre;
            requete.finish();
            annuler();
            reactiver_cles();
            return Resultat::erreur(tr("Impossible de mettre la base à niveau : %1").arg(detail));
        }
    }
    requete.finish();

    if (!valider()) {
        annuler();
        reactiver_cles();
        return Resultat::erreur(tr("Impossible de terminer la mise à niveau de la base."));
    }

    reactiver_cles();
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
