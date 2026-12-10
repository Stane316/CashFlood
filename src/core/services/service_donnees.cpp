// ----------------------------------------------------------------------------
// service_donnees.cpp
// Rôle    : sauvegarder la base puis effacer les données, dans cet ordre (M7, S1).
// Module  : M7 (réinitialisation et sauvegarde)   Exigences : EX-D1 à EX-D3 · RM-D1 · RM-D2 · D-11
// Auteur  : Fulbert                     Date : 03/12/2026
// Remarque: la sauvegarde copie un fichier : elle se fait HORS de toute transaction SQL (R-TX).
//           La réinitialisation, elle, est déjà groupée par GestionnaireBase::vider_donnees().
// ----------------------------------------------------------------------------
#include "service_donnees.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QVariant>

#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_objectif_epargne.h"
#include "core/donnees/depot_recurrence.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/modele/filtre_transactions.h"

namespace
{
// Nom de la base temporaire des tests : il n'y a alors aucun fichier à copier.
const QString BASE_EN_MEMOIRE = QStringLiteral(":memory:");

// Extension du fichier de copie en cours d'écriture.
const QString SUFFIXE_PARTIEL = QStringLiteral(".partiel");

// Deux chemins désignent-ils le même fichier ? Windows ne distingue pas la casse.
bool meme_chemin(const QString &gauche, const QString &droite)
{
    if (gauche.isEmpty() || droite.isEmpty()) {
        return false;
    }
#ifdef Q_OS_WIN
    return gauche.compare(droite, Qt::CaseInsensitive) == 0;
#else
    return gauche == droite;
#endif
}

// Lit la version de schéma d'un fichier SQLite, ou -1 s'il n'est pas lisible. La connexion
// est ouverte, utilisée puis retirée DANS cette fonction : aucune copie de QSqlDatabase
// ne survit (RT-19).
int lire_version_schema(const QString &chemin)
{
    const QString nom_connexion = QStringLiteral("cashflood_verif_sauvegarde");
    int version = -1;
    {
        QSqlDatabase base = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), nom_connexion);
        base.setDatabaseName(chemin);
        // Lecture seule : vérifier ne doit jamais modifier le fichier vérifié.
        base.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
        if (base.open()) {
            QSqlQuery requete(base);
            if (requete.exec(QStringLiteral("PRAGMA user_version")) && requete.next()) {
                version = requete.value(0).toInt();
            }
            requete.finish();
            base.close();
        }
    }
    QSqlDatabase::removeDatabase(nom_connexion);
    return version;
}
} // namespace

ServiceDonnees::ServiceDonnees(GestionnaireBase *gestionnaire,
                               DepotCompte *depot_compte,
                               DepotTransaction *depot_transaction,
                               DepotBudget *depot_budget,
                               DepotCategorie *depot_categorie,
                               QObject *parent)
    : QObject(parent)
    , m_gestionnaire(gestionnaire)
    , m_depot_compte(depot_compte)
    , m_depot_transaction(depot_transaction)
    , m_depot_budget(depot_budget)
    , m_depot_categorie(depot_categorie)
{
}

bool ServiceDonnees::est_pret() const
{
    return m_gestionnaire != nullptr && m_depot_compte != nullptr
           && m_depot_transaction != nullptr && m_depot_budget != nullptr
           && m_depot_categorie != nullptr;
}

void ServiceDonnees::definir_depot_objectifs(DepotObjectifEpargne *depot)
{
    m_depot_objectifs = depot;
}

void ServiceDonnees::definir_depot_recurrences(DepotRecurrence *depot)
{
    m_depot_recurrences = depot;
}

ServiceDonnees::Resume ServiceDonnees::resume() const
{
    // Rien à compter sans les dépôts : un résumé vide, pas un plantage.
    if (!est_pret()) {
        return Resume();
    }

    Resume resume;
    resume.comptes = m_depot_compte->lister().size();
    // Un filtre vide = toutes les transactions.
    resume.transactions = m_depot_transaction->lister(FiltreTransactions()).size();
    resume.budgets = m_depot_budget->lister().size();
    // Toutes les catégories : celles par défaut seront recréées, les autres disparaissent.
    resume.categories = m_depot_categorie->lister().size();
    resume.objectifs_epargne = m_depot_objectifs == nullptr ? 0 : m_depot_objectifs->compter();
    resume.recurrences = m_depot_recurrences == nullptr ? 0 : m_depot_recurrences->compter();
    return resume;
}

QString ServiceDonnees::nom_sauvegarde_propose(const QDate &date) const
{
    // Une date invalide ne doit jamais produire "cashflood_.db" : on propose celle du jour.
    const QDate jour = date.isValid() ? date : QDate::currentDate();
    return QStringLiteral("cashflood_%1.db").arg(jour.toString(QStringLiteral("yyyy-MM-dd")));
}

bool ServiceDonnees::verifier_sauvegarde(const QString &chemin) const
{
    if (m_gestionnaire == nullptr || chemin.trimmed().isEmpty()) {
        return false;
    }

    if (!QFileInfo::exists(chemin)) {
        return false;
    }

    const int version = lire_version_schema(chemin);
    return version >= 0 && version == m_gestionnaire->version_schema();
}

bool ServiceDonnees::copier_la_base(const QString &source, const QString &partiel)
{
    // Le mode de journalisation décide de ce qu'est « la base » : en "delete", tout est dans le
    // fichier ".db" ; en WAL, les dernières transactions vivent dans le fichier "-wal" tant
    // qu'aucun point de reprise n'a eu lieu. Copier le seul ".db" donnerait alors une sauvegarde
    // silencieusement incomplète (mesuré au M7 : 1 compte dans la base, 0 dans la copie).
    bool en_wal = false;
    QSqlQuery mode(m_gestionnaire->base());
    if (mode.exec(QStringLiteral("PRAGMA journal_mode")) && mode.next()) {
        en_wal = mode.value(0).toString().compare(QStringLiteral("wal"), Qt::CaseInsensitive) == 0;
    }
    mode.finish();

    if (!en_wal) {
        return QFile::copy(source, partiel);
    }

    // VACUUM INTO écrit une base complète (fichier "-wal" compris) et autonome, en un seul
    // fichier : c'est la copie juste quand la copie de fichier ne l'est pas. Le chemin passe par
    // une chaîne SQL : on double l'apostrophe, sinon un dossier « l'été » casserait la requête.
    QString chemin_sql = partiel;
    chemin_sql.replace(QLatin1Char('\''), QLatin1String("''"));
    QSqlQuery copie(m_gestionnaire->base());
    const bool copiee = copie.exec(QStringLiteral("VACUUM INTO '%1'").arg(chemin_sql));
    copie.finish();
    return copiee;
}

Resultat ServiceDonnees::sauvegarder(const QString &destination)
{
    if (!est_pret()) {
        return Resultat::erreur(tr("Le service des données n'est pas initialisé."));
    }

    if (destination.trimmed().isEmpty()) {
        return Resultat::erreur(tr("Choisissez un emplacement pour la sauvegarde."));
    }

    const QString source = m_gestionnaire->base().databaseName();
    if (source.isEmpty() || source == BASE_EN_MEMOIRE) {
        return Resultat::erreur(
            tr("La base actuelle est temporaire : il n'y a pas de fichier à sauvegarder."));
    }

    // Copier la base sur elle-même la détruirait : on compare les chemins réels, sans tenir
    // compte de la casse sous Windows. Les deux formes sont testées car le chemin réel de la
    // destination n'existe pas toujours alors que la base est ouverte.
    if (meme_chemin(QFileInfo(source).canonicalFilePath(),
                     QFileInfo(destination).canonicalFilePath())
        || meme_chemin(QDir::cleanPath(QFileInfo(source).absoluteFilePath()),
                        QDir::cleanPath(QFileInfo(destination).absoluteFilePath()))) {
        return Resultat::erreur(tr("Choisissez un autre fichier que la base elle-même."));
    }

    // Un dossier n'est pas un fichier de sauvegarde : le refuser tôt évite une copie inutile
    // et un message moins clair au moment du renommage.
    if (QFileInfo(destination).isDir()) {
        return Resultat::erreur(tr("Choisissez un fichier de sauvegarde, pas un dossier."));
    }

    // 1) copie vers un fichier provisoire (VACUUM INTO si la base est en WAL) ; 2) vérification ;
    // 3) seulement alors, le nom final.
    const QString partiel = destination + SUFFIXE_PARTIEL;
    QFile::remove(partiel);
    if (!copier_la_base(source, partiel)) {
        // La copie retire normalement sa destination en cas d'échec ; on le refait par sécurité
        // pour ne jamais laisser un .partiel derrière nous.
        QFile::remove(partiel);
        return Resultat::erreur(
            tr("La copie a échoué. Vérifiez l'emplacement choisi et l'espace disponible."));
    }

    if (!verifier_sauvegarde(partiel)) {
        QFile::remove(partiel);
        return Resultat::erreur(tr("La sauvegarde créée est illisible : elle a été annulée."));
    }

    // Une sauvegarde plus ancienne au même nom est remplacée (la boîte d'enregistrement a déjà
    // demandé confirmation à l'utilisateur).
    if (QFileInfo::exists(destination) && !QFile::remove(destination)) {
        QFile::remove(partiel);
        return Resultat::erreur(tr("Impossible de remplacer le fichier existant."));
    }
    if (!QFile::rename(partiel, destination)) {
        QFile::remove(partiel);
        return Resultat::erreur(tr("Impossible de finaliser la sauvegarde."));
    }
    return Resultat::ok();
}

Resultat ServiceDonnees::reinitialiser(const QString &destination_sauvegarde)
{
    // Sauvegarde HORS de toute transaction SQL : elle copie un fichier, elle n'écrit rien dans
    // la base. Si elle échoue, on s'arrête ici et AUCUNE donnée n'est effacée (RM-D2).
    const Resultat sauvegarde = sauvegarder(destination_sauvegarde);
    if (!sauvegarde.est_succes()) {
        return Resultat::erreur(tr("%1 Rien n'a été effacé.").arg(sauvegarde.message()));
    }

    return reinitialiser_sans_sauvegarde();
}

Resultat ServiceDonnees::reinitialiser_sans_sauvegarde()
{
    if (!est_pret()) {
        return Resultat::erreur(tr("Le service des données n'est pas initialisé."));
    }

    const Resultat resultat = m_gestionnaire->vider_donnees(true);
    if (!resultat.est_succes()) {
        return resultat;
    }

    // Signal émis après le succès seulement : un échec de vider_donnees() ne doit pas faire
    // croire aux pages que la base a été réinitialisée (RT-17).
    emit donnees_reinitialisees();
    return Resultat::ok();
}
