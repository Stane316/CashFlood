// ----------------------------------------------------------------------------
// gestionnaire_base.cpp
// Rôle    : implementation de gestionnaire_base.h : ouverture, schema v3, migrations.
// Module  : M1 (base), RT-13
// Auteur  : Stane            Date : 26/11/2026
// ----------------------------------------------------------------------------
#include "gestionnaire_base.h"

#include "core/modele/palette_categories.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QSet>
#include <QStringList>
#include <QVariant>
#include <QtDebug>

namespace {

// Version du schema que ce code sait creer (stockee dans PRAGMA user_version).
// S13 : 4 -> 5 (objectifs et versements explicites d'epargne).
const int VERSION_SCHEMA_ACTUELLE = 6;
const int VERSION_SCHEMA_V5 = 5;
const int VERSION_SCHEMA_V4 = 4;

// Version intermediaire : une migration ecrit la version qu'elle PRODUIT, jamais la version
// courante. Sans cela, une base v1 serait annotee « 3 » des la premiere etape alors que la
// colonne d'ordre des categories manquerait encore — et l'ouverture suivante ne migrerait
// plus rien. C'est le piege que la chaine de migrations du lot L5 devait eviter.
const int VERSION_SCHEMA_V2 = 2;

// Meme raison que VERSION_SCHEMA_V2, et c'est un piege qui a failli etre pose au sprint 08 :
// chaque migration doit ecrire la version qu'elle produit (v2 -> v3 = 3, v3 -> v4 = 4),
// jamais la version actuelle. Une base intermediaire serait sinon annotee trop recente. Chaque migration ecrit la version
// qu'elle PRODUIT.
const int VERSION_SCHEMA_V3 = 3;

// Rang reserve a la categorie systeme : elle doit rester la derniere de la liste, sans qu'on
// ait jamais a la deplacer (elle est refusee par deplacer()). Les categories de l'utilisateur
// prennent 1, 2, 3... : le rang reste lisible en base et ne peut pas la depasser.
const int ORDRE_CATEGORIE_SYSTEME = 1000000;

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
QStringList ordres_schema();
QStringList ordres_schema_v4();
QStringList ordres_schema_v5();
QStringList ordres_schema_v6();

QStringList ordres_schema()
{
    return QStringList()
           << QStringLiteral("CREATE TABLE comptes ("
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
                  // Schema v3 (lot L5) : rang d'affichage. Le defaut 0 n'est jamais ecrit par
                  // l'application (le depot calcule le rang, le socle remplit les neuf categories)
                  // : il ne sert qu'a rendre la colonne obligatoire sans casser un ALTER TABLE.
                  "  ordre INTEGER NOT NULL DEFAULT 0,"
                  "  couleur TEXT NOT NULL DEFAULT '')")
           << ordre_creation_transactions(QStringLiteral("transactions"))
           << QStringLiteral("CREATE TABLE budgets ("
                             "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
                             "  nom TEXT NOT NULL,"
                             "  plafond INTEGER NOT NULL CHECK (plafond > 0),"
                             "  cree_le TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)")
           << QStringLiteral(
                  "CREATE TABLE budget_categories ("
                  "  budget_id INTEGER NOT NULL REFERENCES budgets(id) ON DELETE CASCADE,"
                  "  categorie_id INTEGER NOT NULL REFERENCES categories(id) ON DELETE CASCADE,"
                  "  PRIMARY KEY (budget_id, categorie_id))")
           << QStringLiteral("CREATE TABLE parametres ("
                             "  cle TEXT PRIMARY KEY,"
                             "  valeur TEXT NOT NULL)")
           << QStringLiteral("CREATE INDEX idx_transactions_date ON transactions(date_operation)")
           << QStringLiteral("CREATE INDEX idx_transactions_compte ON transactions(compte_id)")
           << QStringLiteral(
                  "CREATE INDEX idx_transactions_categorie ON transactions(categorie_id)")
           << QStringLiteral(
                  "CREATE INDEX idx_budget_categories_categorie ON "
                      "budget_categories(categorie_id)")
           // --- Schema v4 (sprint 08, BO-3) : les etiquettes libres -------------
           // Deux tables, aucune colonne ajoutee aux tables existantes : une operation porte
           // plusieurs etiquettes, la relation est donc many-to-many et vit ici.
           // nom UNIQUE COLLATE NOCASE : premier filet (ASCII). Le controle complet, accents
           // compris, est fait en C++ par DepotEtiquette::nom_existe, comme pour les
           // categories -- SQLite ne compare sans casse que l'ASCII.
           << QStringLiteral("CREATE TABLE etiquettes ("
                             "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
                             "  nom TEXT NOT NULL UNIQUE COLLATE NOCASE,"
                             "  couleur TEXT NOT NULL DEFAULT '',"
                             "  ordre INTEGER NOT NULL DEFAULT 0,"
                             "  est_systeme INTEGER NOT NULL DEFAULT 0 "
                             "      CHECK (est_systeme IN (0, 1)))")
           // ON DELETE CASCADE des deux cotes : supprimer une etiquette retire ses liaisons,
           // supprimer une operation retire les siennes. Dans les deux cas rien d'autre n'est
           // detruit -- une operation ne depend jamais d'une etiquette.
           << QStringLiteral(
                  "CREATE TABLE transaction_etiquettes ("
                  "  transaction_id INTEGER NOT NULL "
                  "      REFERENCES transactions(id) ON DELETE CASCADE,"
                  "  etiquette_id INTEGER NOT NULL "
                  "      REFERENCES etiquettes(id) ON DELETE CASCADE,"
                  "  PRIMARY KEY (transaction_id, etiquette_id))")
           // Index sur etiquette_id : la question « quelles operations portent cette
           // etiquette » est celle du filtre, donc celle qu'on pose tout le temps.
           << QStringLiteral(
                  "CREATE INDEX idx_transaction_etiquettes_etiquette ON "
                      "transaction_etiquettes(etiquette_id)")
           // --- Schema v5 (S13, N-8) : objectifs et versements explicites -------------
           // Le total est une projection materialisee maintenue dans la transaction du depot;
           // les lignes de versement restent la seule source de verite. Le lien de transaction
           // est declaratif et ON DELETE SET NULL preserve le versement si sa reference disparait.
           << QStringLiteral("CREATE TABLE objectifs_epargne ("
                             "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
                             "  nom TEXT NOT NULL CHECK (length(trim(nom)) BETWEEN 1 AND 80),"
                             "  montant_cible_cents INTEGER NOT NULL CHECK (montant_cible_cents > 0),"
                             "  montant_epargne_cents INTEGER NOT NULL DEFAULT 0 "
                             "      CHECK (montant_epargne_cents >= 0),"
                             "  date_echeance TEXT NULL CHECK (date_echeance IS NULL OR "
                             "      (date_echeance GLOB '[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]' "
                             "       AND date(date_echeance) IS NOT NULL)),"
                             "  date_creation TEXT NOT NULL CHECK ("
                             "      date_creation GLOB '[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]' "
                             "      AND date(date_creation) IS NOT NULL),"
                             "  cloture INTEGER NOT NULL DEFAULT 0 CHECK (cloture IN (0, 1)),"
                             "  note TEXT NOT NULL DEFAULT '')")
           << QStringLiteral("CREATE TABLE versements_epargne ("
                             "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
                             "  objectif_id INTEGER NOT NULL REFERENCES objectifs_epargne(id) "
                             "      ON DELETE CASCADE,"
                             "  montant_cents INTEGER NOT NULL CHECK (montant_cents > 0),"
                             "  date TEXT NOT NULL CHECK ("
                             "      date GLOB '[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]' "
                             "      AND date(date) IS NOT NULL),"
                             "  note TEXT NOT NULL DEFAULT '',"
                             "  transaction_id INTEGER NULL REFERENCES transactions(id) "
                             "      ON DELETE SET NULL)")
           << QStringLiteral("CREATE INDEX idx_objectifs_epargne_echeance ON "
                             "objectifs_epargne(cloture, date_echeance)")
           << QStringLiteral("CREATE INDEX idx_versements_epargne_objectif_date ON "
                             "versements_epargne(objectif_id, date, id)")
           // --- Schema v6 (S15, BO-5) : modèles de récurrence et provenance des occurrences.
           << QStringLiteral("CREATE TABLE IF NOT EXISTS recurrences ("
                             "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
                             "  nom TEXT NOT NULL CHECK (length(trim(nom)) BETWEEN 1 AND 80),"
                             "  type TEXT NOT NULL CHECK (type IN ('revenu', 'depense')),"
                             "  montant_cents INTEGER NOT NULL CHECK (montant_cents > 0),"
                             "  compte_id INTEGER NOT NULL REFERENCES comptes(id) ON DELETE CASCADE,"
                             "  categorie_id INTEGER NOT NULL REFERENCES categories(id) ON DELETE RESTRICT,"
                             "  periode TEXT NOT NULL CHECK (periode IN ('mensuel', 'hebdomadaire')),"
                             "  jour_du_mois INTEGER NULL CHECK (jour_du_mois IS NULL OR jour_du_mois BETWEEN 1 AND 31),"
                             "  jour_de_semaine INTEGER NULL CHECK (jour_de_semaine IS NULL OR jour_de_semaine BETWEEN 1 AND 7),"
                             "  date_debut TEXT NOT NULL CHECK (date_debut GLOB '[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]' AND date(date_debut) IS NOT NULL),"
                             "  date_fin TEXT NULL CHECK (date_fin IS NULL OR (date_fin GLOB '[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]' AND date(date_fin) IS NOT NULL AND date_fin >= date_debut)),"
                             "  actif INTEGER NOT NULL DEFAULT 1 CHECK (actif IN (0, 1)),"
                             "  derniere_generation TEXT NULL CHECK (derniere_generation IS NULL OR (derniere_generation GLOB '[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]' AND date(derniere_generation) IS NOT NULL)),"
                             "  note TEXT NOT NULL DEFAULT '',"
                             "  CHECK ((periode = 'mensuel' AND jour_du_mois IS NOT NULL AND jour_de_semaine IS NULL) OR (periode = 'hebdomadaire' AND jour_du_mois IS NULL AND jour_de_semaine IS NOT NULL)))")
           << QStringLiteral("ALTER TABLE transactions ADD COLUMN recurrence_id INTEGER NULL REFERENCES recurrences(id) ON DELETE SET NULL")
           << QStringLiteral("ALTER TABLE transactions ADD COLUMN echeance TEXT NULL CHECK (echeance IS NULL OR (echeance GLOB '[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]' AND date(echeance) IS NOT NULL))")
           << QStringLiteral("CREATE UNIQUE INDEX IF NOT EXISTS uq_transactions_recurrence_echeance ON transactions(recurrence_id, echeance) WHERE recurrence_id IS NOT NULL AND echeance IS NOT NULL")
           << QStringLiteral("CREATE INDEX IF NOT EXISTS idx_recurrences_actif_debut ON recurrences(actif, date_debut, date_fin)");
}

// Les ordres SQL de la v4, dans l'ordre. Une seule definition, lue par le schema neuf ET par
// migrer_v3_vers_v4() : c'est la regle deja appliquee a la table transactions (ordre_creation_
// transactions), etendue a un bloc entier.
QStringList ordres_schema_v4()
{
    QStringList v4;
    const QStringList tous = ordres_schema();
    for (const QString &ordre : tous) {
        if (ordre.startsWith(QStringLiteral("CREATE TABLE etiquettes"))
            || ordre.startsWith(QStringLiteral("CREATE TABLE transaction_etiquettes"))
            || ordre.startsWith(QStringLiteral("CREATE INDEX idx_transaction_etiquettes"))) {
            v4.append(ordre);
        }
    }
    return v4;
}

// Les objets v5 sont ajoutes a part pour que la migration v3 -> v4 continue a creer
// exactement la v4 et ecrive explicitement user_version=4.
QStringList ordres_schema_v5()
{
    QStringList v5;
    const QStringList tous = ordres_schema();
    for (const QString &ordre : tous) {
        if (ordre.startsWith(QStringLiteral("CREATE TABLE objectifs_epargne"))
            || ordre.startsWith(QStringLiteral("CREATE TABLE versements_epargne"))
            || ordre.startsWith(QStringLiteral("CREATE INDEX idx_objectifs_epargne"))
            || ordre.startsWith(QStringLiteral("CREATE INDEX idx_versements_epargne"))) {
            v5.append(ordre);
        }
    }
    return v5;
}

// DDL v6 réutilisé par le schéma neuf et la migration v5 -> v6.
QStringList ordres_schema_v6()
{
    QStringList v6;
    const QStringList tous = ordres_schema();
    for (const QString &ordre : tous) {
        if (ordre.startsWith(QStringLiteral("CREATE TABLE IF NOT EXISTS recurrences"))
            || ordre.startsWith(QStringLiteral("ALTER TABLE transactions ADD COLUMN recurrence_id"))
            || ordre.startsWith(QStringLiteral("ALTER TABLE transactions ADD COLUMN echeance"))
            || ordre.startsWith(QStringLiteral("CREATE UNIQUE INDEX IF NOT EXISTS uq_transactions_recurrence"))
            || ordre.startsWith(QStringLiteral("CREATE INDEX IF NOT EXISTS idx_recurrences_actif"))) {
            v6.append(ordre);
        }
    }
    return v6;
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
    if (m_base.isOpen()) {
        return Resultat::erreur(tr("La base de données est déjà ouverte."));
    }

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
        // l'ordre est sans effet a l'interieur d'une transaction : on le donne donc ici, avant
        // tout.
        QSqlQuery pragma(m_base);
        if (!pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON"))) {
            const QString detail = pragma.lastError().text();
            qWarning() << "Activation des cles etrangeres impossible :" << detail;
            return Resultat::erreur(
                tr("Impossible de préparer la base de données : %1").arg(detail));
        }
    }

    // 0 = base neuve ; 1 et plus = schema deja en place. Une valeur negative signifie que la
    // lecture a echoue : ce n'est PAS une base neuve. Confondre les deux ferait recreer un schema
    // par-dessus une base existante et masquerait l'erreur reelle (Dossier 02, 4.6).
    const int version = version_schema();
    if (version < 0) {
        return Resultat::erreur(
            tr("Impossible de lire la version du schéma de la base de données."));
    }

    // Base neuve : on cree directement le schema de la version actuelle.
    if (version == 0) {
        return creer_schema();
    }

    // Base d'une version anterieure : on la met a niveau, on ne la recree pas (les donnees de
    // l'utilisateur sont dedans).
    if (version == 1) {
        // Chaine : chaque etape met a niveau d'UNE version, et la suivante reprend la main.
        // Une base v1 traverse donc v1 -> v2 -> v3 -> v4 -> v5 dans la meme ouverture.
        const Resultat vers_v2 = migrer_v1_vers_v2();
        if (!vers_v2.est_succes()) {
            return vers_v2;
        }
        const Resultat vers_v3 = migrer_v2_vers_v3();
        if (!vers_v3.est_succes()) {
            return vers_v3;
        }
        const Resultat vers_v4 = migrer_v3_vers_v4();
        if (!vers_v4.est_succes()) {
            return vers_v4;
        }
        const Resultat vers_v5 = migrer_v4_vers_v5();
        return vers_v5.est_succes() ? migrer_v5_vers_v6() : vers_v5;
    }

    if (version == 2) {
        const Resultat vers_v3 = migrer_v2_vers_v3();
        if (!vers_v3.est_succes()) {
            return vers_v3;
        }
        const Resultat vers_v4 = migrer_v3_vers_v4();
        if (!vers_v4.est_succes()) {
            return vers_v4;
        }
        const Resultat vers_v5 = migrer_v4_vers_v5();
        return vers_v5.est_succes() ? migrer_v5_vers_v6() : vers_v5;
    }

    // Base v3 : elle reçoit d'abord les étiquettes v4, puis les tables v5.
    if (version == 3) {
        const Resultat vers_v4 = migrer_v3_vers_v4();
        if (!vers_v4.est_succes()) return vers_v4;
        const Resultat vers_v5 = migrer_v4_vers_v5();
        return vers_v5.est_succes() ? migrer_v5_vers_v6() : vers_v5;
    }

    // Base v4 : migration additive d'objectifs et de versements.
    if (version == VERSION_SCHEMA_V4) {
        const Resultat vers_v5 = migrer_v4_vers_v5();
        return vers_v5.est_succes() ? migrer_v5_vers_v6() : vers_v5;
    }
    if (version == VERSION_SCHEMA_V5) {
        return migrer_v5_vers_v6();
    }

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
    m_lot_actif = false;
    m_transaction_interne = false;
    if (m_base.isOpen()) {
        m_base.close();
    }

    // On vide NOTRE copie avant de retirer la connexion : tant qu'une copie de QSqlDatabase
    // vit, Qt avertit "connection still in use".
    m_base = QSqlDatabase();

    if (QSqlDatabase::contains(m_nom_connexion)) {
        QSqlDatabase::removeDatabase(m_nom_connexion);
    }
}

QSqlDatabase GestionnaireBase::base() const
{
    return m_base;
}

bool GestionnaireBase::commencer()
{
    if (!m_lot_actif) {
        return m_base.transaction();
    }
    if (m_transaction_interne) {
        return false;
    }
    QSqlQuery requete(m_base);
    if (!requete.exec(QStringLiteral("SAVEPOINT cashflood_service"))) {
        return false;
    }
    m_transaction_interne = true;
    return true;
}

bool GestionnaireBase::valider()
{
    if (!m_lot_actif) {
        return m_base.commit();
    }
    if (!m_transaction_interne) {
        return false;
    }
    QSqlQuery requete(m_base);
    if (!requete.exec(QStringLiteral("RELEASE SAVEPOINT cashflood_service"))) {
        return false;
    }
    m_transaction_interne = false;
    return true;
}

bool GestionnaireBase::annuler()
{
    if (!m_lot_actif) {
        return m_base.rollback();
    }
    if (!m_transaction_interne) {
        return false;
    }
    QSqlQuery requete(m_base);
    if (!requete.exec(QStringLiteral("ROLLBACK TO SAVEPOINT cashflood_service"))) {
        return false;
    }
    if (!requete.exec(QStringLiteral("RELEASE SAVEPOINT cashflood_service"))) {
        return false;
    }
    m_transaction_interne = false;
    return true;
}

bool GestionnaireBase::commencer_lot()
{
    if (m_lot_actif || !m_base.transaction()) {
        return false;
    }
    m_lot_actif = true;
    m_transaction_interne = false;
    return true;
}

bool GestionnaireBase::valider_lot()
{
    if (!m_lot_actif || m_transaction_interne || !m_base.commit()) {
        return false;
    }
    m_lot_actif = false;
    return true;
}

bool GestionnaireBase::annuler_lot()
{
    if (!m_lot_actif || !m_base.rollback()) {
        return false;
    }
    m_lot_actif = false;
    m_transaction_interne = false;
    return true;
}

int GestionnaireBase::version_schema() const
{
    QSqlQuery requete(m_base);
    if (!requete.exec(QStringLiteral("PRAGMA user_version")) || !requete.next()) {
        return -1;
    }
    return requete.value(0).toInt();
}

Resultat GestionnaireBase::creer_schema()
{
    // Une seule transaction autour de TOUT : une erreur au milieu ne laisse jamais une base
    // a moitie creee, impossible a rouvrir proprement.
    if (!commencer()) {
        return Resultat::erreur(tr("Impossible de démarrer la création de la base."));
    }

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
        << QStringLiteral("PRAGMA user_version = %1").arg(VERSION_SCHEMA_V2);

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

Resultat GestionnaireBase::migrer_v2_vers_v3()
{
    // v2 -> v3 : la table categories gagne son rang d'affichage. ALTER TABLE ADD COLUMN suffit
    // (la colonne a une valeur par defaut), il n'y a pas de table a reconstruire.
    //
    // Les rangs sont remplis avec les IDENTIFIANTS : c'est exactement l'ordre que le depot
    // affichait jusqu'ici (ORDER BY id), donc l'utilisateur retrouve ses categories dans le
    // meme ordre apres la mise a niveau. « Divers » recoit le rang reserve, pour rester la
    // derniere de la liste.
    if (!commencer()) {
        return Resultat::erreur(tr("Impossible de démarrer la mise à niveau de la base."));
    }

    QSqlQuery requete(m_base);
    const QStringList ordres = QStringList()
        << QStringLiteral("ALTER TABLE categories ADD COLUMN ordre INTEGER NOT NULL DEFAULT 0")
        // PRAGMA n'accepte pas de valeur liee : les deux nombres viennent du code, jamais
        // d'une saisie, donc la concatenation est sans risque ici.
        << QStringLiteral("UPDATE categories SET ordre = id WHERE est_systeme = 0")
        << QStringLiteral("UPDATE categories SET ordre = %1 WHERE est_systeme = 1")
               .arg(ORDRE_CATEGORIE_SYSTEME)
        // VERSION_SCHEMA_V3 et NON VERSION_SCHEMA_ACTUELLE : cette etape produit la v3, et
        // la v4 a ses propres tables (voir la constante, et le piege qu'elle documente).
        << QStringLiteral("PRAGMA user_version = %1").arg(VERSION_SCHEMA_V3);

    for (const QString &ordre : ordres) {
        if (!requete.exec(ordre)) {
            const QString detail = requete.lastError().text();
            qWarning() << "Mise a niveau v2 -> v3 impossible :" << detail << "|" << ordre;
            requete.finish();
            annuler();
            return Resultat::erreur(tr("Impossible de mettre la base à niveau : %1").arg(detail));
        }
    }
    requete.finish();

    if (!valider()) {
        annuler();
        return Resultat::erreur(tr("Impossible de terminer la mise à niveau de la base."));
    }

    return Resultat::ok();
}

Resultat GestionnaireBase::migrer_v3_vers_v4()
{
    // v3 -> v4 : deux tables NEUVES, aucune table reconstruite, aucune colonne ajoutee.
    // C'est la migration la plus simple de la chaine, et c'est voulu : la v4 est la premiere
    // version dont le contenu (les etiquettes) ne touche a rien de ce qui existait deja.
    //
    // CREATE TABLE sans « IF NOT EXISTS » : si les tables existaient deja alors que la
    // version dit 3, la base est incoherente, et le refus est plus honnete que le silence.
    // L'ordre SQL est ecrit une seule fois (ordres_schema_v4) : le schema neuf et la
    // migration ne peuvent donc pas diverger.
    if (!commencer()) {
        return Resultat::erreur(tr("Impossible de démarrer la mise à niveau de la base."));
    }

    QSqlQuery requete(m_base);
    const QStringList ordres = ordres_schema_v4()
                               << QStringLiteral("PRAGMA user_version = %1")
                                      .arg(VERSION_SCHEMA_V4);

    for (const QString &ordre : ordres) {
        if (!requete.exec(ordre)) {
            const QString detail = requete.lastError().text();
            qWarning() << "Mise a niveau v3 -> v4 impossible :" << detail << "|" << ordre;
            requete.finish();
            annuler();
            return Resultat::erreur(tr("Impossible de mettre la base à niveau : %1").arg(detail));
        }
    }
    requete.finish();

    if (!valider()) {
        annuler();
        return Resultat::erreur(tr("Impossible de terminer la mise à niveau de la base."));
    }

    return Resultat::ok();
}

Resultat GestionnaireBase::migrer_v4_vers_v5()
{
    // Migration strictement additive : aucune table v4 n'est reconstruite ou re-ecrite.
    if (!commencer()) {
        return Resultat::erreur(tr("Impossible de démarrer la mise à niveau de la base."));
    }

    QSqlQuery requete(m_base);
    const QStringList ordres = ordres_schema_v5()
                               << QStringLiteral("PRAGMA user_version = %1")
                                      .arg(VERSION_SCHEMA_V5);
    for (const QString &ordre : ordres) {
        if (!requete.exec(ordre)) {
            const QString detail = requete.lastError().text();
            qWarning() << "Mise a niveau v4 -> v5 impossible :" << detail << "|" << ordre;
            requete.finish();
            annuler();
            return Resultat::erreur(tr("Impossible de mettre la base à niveau : %1").arg(detail));
        }
    }
    requete.finish();
    if (!valider()) {
        annuler();
        return Resultat::erreur(tr("Impossible de terminer la mise à niveau de la base."));
    }
    return Resultat::ok();
}

Resultat GestionnaireBase::migrer_v5_vers_v6()
{
    if (!commencer()) {
        return Resultat::erreur(tr("Impossible de démarrer la mise à niveau v5 → v6."));
    }
    QSqlQuery requete(m_base);
    QStringList ordres = ordres_schema_v6();
    // Les fixtures de migration et les reprises interrompues peuvent déjà porter l'une des
    // colonnes additives. Vérifier leur présence évite une seconde ALTER sans masquer les
    // contrôles de version, de table ni d'index.
    QSet<QString> colonnes_transactions;
    QSqlQuery colonnes(m_base);
    if (colonnes.exec(QStringLiteral("PRAGMA table_info(transactions)"))) {
        while (colonnes.next()) colonnes_transactions.insert(colonnes.value(1).toString());
    }
    colonnes.finish();
    QStringList ordres_effectifs;
    for (const QString &ordre : ordres) {
        if (ordre.startsWith(QStringLiteral("ALTER TABLE transactions ADD COLUMN recurrence_id"))
            && colonnes_transactions.contains(QStringLiteral("recurrence_id"))) continue;
        if (ordre.startsWith(QStringLiteral("ALTER TABLE transactions ADD COLUMN echeance"))
            && colonnes_transactions.contains(QStringLiteral("echeance"))) continue;
        ordres_effectifs.append(ordre);
    }
    ordres_effectifs.append(QStringLiteral("PRAGMA user_version = %1").arg(VERSION_SCHEMA_ACTUELLE));
    for (const QString &ordre : ordres_effectifs) {
        if (!requete.exec(ordre)) {
            const QString detail = requete.lastError().text();
            qWarning() << "Mise a niveau v5 -> v6 impossible :" << detail << "|" << ordre;
            requete.finish();
            annuler();
            return Resultat::erreur(tr("Impossible de mettre la base à niveau : %1").arg(detail));
        }
    }
    requete.finish();
    if (!valider()) {
        annuler();
        return Resultat::erreur(tr("Impossible de terminer la mise à niveau v5 → v6."));
    }
    return Resultat::ok();
}

Resultat GestionnaireBase::inserer_categories_par_defaut()
{
    // Une seule fonction pour l'ouverture ET la reinitialisation : sinon deux listes a tenir
    // a jour. Elle n'ouvre pas de transaction : c'est l'appelant qui groupe (R-TX).
    QSqlQuery requete(m_base);
    // BO-3 (CO-3, CO-4) : la couleur est écrite dès la création, dans la même insertion que
    // le nom. « Divers » reçoit la teinte neutre, les autres leur teinte de palette selon
    // leur rang : deux bases neuves donnent donc exactement les mêmes couleurs (D4), sans
    // qu'aucun rattrapage ne soit nécessaire plus tard.
    if (!requete.prepare(QStringLiteral(
            "INSERT INTO categories (nom, est_systeme, couleur, ordre) VALUES (?, ?, ?, ?)")))
        return Resultat::erreur(tr("Impossible de préparer les catégories : %1")
                                    .arg(requete.lastError().text()));

    const QStringList noms = categories_par_defaut();
    int rang = 0;
    for (const QString &nom : noms) {
        ++rang;
        const bool systeme = nom == NOM_CATEGORIE_SYSTEME;
        requete.addBindValue(nom);
        requete.addBindValue(systeme ? 1 : 0);
        // Couleur : neutre pour « Divers » (elle ne se choisit pas), teinte de palette pour
        // les autres, choisie par le rang — jamais un tirage au hasard, sinon la meme base
        // ne se ressemblerait plus d'une installation a l'autre.
        requete.addBindValue(systeme ? PaletteCategories::neutre()
                                     : PaletteCategories::pour_defaut(rang));
        // « Divers » est la derniere de la liste ET recoit le rang reserve : les deux
        // garanties disent la meme chose, l'une pour l'affichage, l'autre pour les calculs.
        requete.addBindValue(systeme ? ORDRE_CATEGORIE_SYSTEME : rang);
        if (!requete.exec()) {
            const QString detail = requete.lastError().text();
            qWarning() << "Insertion de categorie impossible :" << detail;
            return Resultat::erreur(tr("Impossible de créer les catégories : %1").arg(detail));
        }
    }

    return Resultat::ok();
}

Resultat GestionnaireBase::vider_donnees(bool reactiver_accueil)
{
    if (!commencer()) {
        return Resultat::erreur(tr("Impossible de démarrer la réinitialisation."));
    }

    // Ordre impose par les cles etrangeres : supprimer les categories AVANT les transactions
    // violerait la contrainte RESTRICT. Les preferences restent intactes; seuls les marqueurs
    // d'un profil de démonstration effacé seront supprimés plus bas, dans la même transaction.
    // Sprint 08 : les etiquettes sont des donnees de l'utilisateur, pas des preferences.
    // Les liaisons partent avant les etiquettes (la cascade s'en chargerait, mais l'ordre
    // explicite ne depend d'aucun PRAGMA).
    const QStringList ordres = QStringList()
        << QStringLiteral("DELETE FROM objectifs_epargne")
        << QStringLiteral("DELETE FROM recurrences")
        << QStringLiteral("DELETE FROM transaction_etiquettes")
        << QStringLiteral("DELETE FROM etiquettes")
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
    // Les marqueurs de démonstration décrivent les données qui viennent d'être effacées :
    // ils doivent disparaître dans la même transaction, sinon le prochain profil reste bloqué.
    // Les autres préférences sont conservées. Un échec annule l'effacement et ces marqueurs.
    if (!requete.exec(QStringLiteral(
            "DELETE FROM parametres WHERE cle IN ('profil_demo', 'comptes_demo')"))) {
        const QString detail = requete.lastError().text();
        requete.finish(); annuler();
        return Resultat::erreur(tr("Impossible d'effacer les marqueurs de démonstration : %1").arg(detail));
    }
    // Le marqueur d'accueil fait partie de la même transaction que l'effacement.
    if (reactiver_accueil && !requete.exec(QStringLiteral("INSERT OR REPLACE INTO parametres (cle, valeur) VALUES ('premier_lancement_fait', 'reinitialise')"))) {
        const QString detail = requete.lastError().text();
        requete.finish(); annuler();
        return Resultat::erreur(tr("Impossible de réactiver l'accueil : %1").arg(detail));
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
