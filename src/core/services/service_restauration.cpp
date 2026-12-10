// ----------------------------------------------------------------------------
// service_restauration.cpp
// S14 — validation SQLite, préparation migrable, remplacement atomique et rollback.
// ----------------------------------------------------------------------------
#include "service_restauration.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <QUuid>

#include "core/donnees/gestionnaire_base.h"
#include "core/services/service_budget.h"
#include "core/services/service_donnees.h"
#include "core/services/service_transaction.h"

namespace
{
const int VERSION_SCHEMA_MAX = 6;

bool verifier_integrite(const QString &chemin, int *version, QString *motif)
{
    static quint64 compteur = 0;
    const QString nom_connexion = QStringLiteral("cashflood_restore_%1")
                                      .arg(++compteur);
    bool integre = false;
    *version = -1;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), nom_connexion);
        db.setDatabaseName(chemin);
        db.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
        if (!db.open()) {
            *motif = QObject::tr("La copie ne peut pas être ouverte en lecture seule : %1")
                         .arg(db.lastError().text());
        } else {
            {
                QSqlQuery q(db);
                if (!q.exec(QStringLiteral("PRAGMA user_version")) || !q.next()) {
                    *motif = QObject::tr("La version du schéma ne peut pas être lue.");
                } else {
                    *version = q.value(0).toInt();
                }
            }
            if (motif->isEmpty()) {
                QSqlQuery q(db);
                bool ok = q.exec(QStringLiteral("PRAGMA integrity_check"));
                bool une_ligne = false;
                while (ok && q.next()) {
                    une_ligne = true;
                    if (q.value(0).toString() != QStringLiteral("ok")) {
                        ok = false;
                        *motif = QObject::tr("Échec du contrôle d’intégrité SQLite : %1")
                                     .arg(q.value(0).toString());
                    }
                }
                if (ok && !une_ligne) {
                    ok = false;
                    *motif = QObject::tr("Le contrôle d’intégrité SQLite n’a renvoyé aucun résultat.");
                }
                q.finish();
                if (ok) {
                    QSqlQuery fk(db);
                    if (!fk.exec(QStringLiteral("PRAGMA foreign_key_check"))) {
                        ok = false;
                        *motif = QObject::tr("Le contrôle des clés étrangères a échoué.");
                    } else if (fk.next()) {
                        ok = false;
                        *motif = QObject::tr("La copie contient une violation de clé étrangère.");
                    }
                    fk.finish();
                }
                integre = ok;
            }
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(nom_connexion);
    return integre;
}

QString chemin_normalise(const QString &chemin)
{
    const QFileInfo info(chemin);
    const QString canonique = info.canonicalFilePath();
    return canonique.isEmpty() ? QDir::cleanPath(info.absoluteFilePath()) : canonique;
}

} // namespace

ServiceRestauration::ServiceRestauration(GestionnaireBase *gestionnaire, ServiceDonnees *donnees,
                                         ServiceTransaction *transactions, ServiceBudget *budgets,
                                         QObject *parent)
    : QObject(parent)
    , m_gestionnaire(gestionnaire)
    , m_donnees(donnees)
    , m_transactions(transactions)
    , m_budgets(budgets)
{
}

CopieSauvegarde ServiceRestauration::inspecter(const QString &chemin) const
{
    CopieSauvegarde copie;
    copie.chemin = chemin;
    const QFileInfo info(chemin);
    copie.nom = info.fileName();
    copie.taille = info.size();
    copie.modification = info.lastModified();
    if (!info.exists() || !info.isFile()) {
        copie.motif_refus = tr("Le fichier n’existe pas ou n’est pas un fichier ordinaire.");
        return copie;
    }
    if (info.suffix().compare(QStringLiteral("db"), Qt::CaseInsensitive) != 0
        && info.suffix().compare(QStringLiteral("sqlite"), Qt::CaseInsensitive) != 0
        && info.suffix().compare(QStringLiteral("sqlite3"), Qt::CaseInsensitive) != 0) {
        copie.motif_refus = tr("Extension non prise en charge ; choisissez une sauvegarde SQLite.");
        return copie;
    }
    copie.integrite_ok = verifier_integrite(chemin, &copie.version_schema, &copie.motif_refus);
    if (!copie.integrite_ok) {
        return copie;
    }
    if (copie.version_schema < 1 || copie.version_schema > VERSION_SCHEMA_MAX) {
        copie.motif_refus = tr("Schéma %1 non pris en charge par cette version (schémas acceptés : 1 à %2).")
                                .arg(copie.version_schema).arg(VERSION_SCHEMA_MAX);
        return copie;
    }
    copie.compatible = true;
    return copie;
}

QList<CopieSauvegarde> ServiceRestauration::lister(const QString &dossier) const
{
    QList<CopieSauvegarde> copies;
    const QDir repertoire(dossier);
    if (!repertoire.exists()) {
        return copies;
    }
    const QStringList noms = repertoire.entryList(
        QStringList() << QStringLiteral("*.db") << QStringLiteral("*.sqlite")
                      << QStringLiteral("*.sqlite3"),
        QDir::Files | QDir::Readable, QDir::Time | QDir::Reversed);
    for (const QString &nom : noms) {
        copies.append(inspecter(repertoire.absoluteFilePath(nom)));
    }
    return copies;
}

bool ServiceRestauration::verifier_tables_v5(const QString &chemin, QString *motif) const
{
    static quint64 compteur = 0;
    const QString connexion = QStringLiteral("cashflood_restore_tables_%1").arg(++compteur);
    bool ok = true;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connexion);
        db.setDatabaseName(chemin);
        db.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
        if (!db.open()) {
            *motif = tr("La copie préparée ne peut pas être relue.");
            ok = false;
        } else {
            const QStringList tables = QStringList()
                << QStringLiteral("comptes") << QStringLiteral("categories")
                << QStringLiteral("transactions") << QStringLiteral("budgets")
                << QStringLiteral("budget_categories") << QStringLiteral("parametres")
                << QStringLiteral("etiquettes") << QStringLiteral("transaction_etiquettes")
                << QStringLiteral("objectifs_epargne") << QStringLiteral("versements_epargne")
                << QStringLiteral("recurrences");
            QSqlQuery q(db);
            for (const QString &table : tables) {
                q.prepare(QStringLiteral("SELECT 1 FROM sqlite_master WHERE type='table' AND name=?"));
                q.addBindValue(table);
                if (!q.exec() || !q.next()) {
                    *motif = tr("La copie préparée ne contient pas la table requise « %1 ».").arg(table);
                    ok = false;
                    break;
                }
                q.finish();
            }
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(connexion);
    return ok;
}

QString ServiceRestauration::chemin_copie_automatique() const
{
    const QString base = m_gestionnaire->base().databaseName();
    const QFileInfo info(base);
    const QString dossier = info.absolutePath();
    const QString horodatage = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));
    const QString racine = QStringLiteral("avant_restauration_%1").arg(horodatage);
    QString candidat = QDir(dossier).filePath(racine + QStringLiteral(".db"));
    for (int n = 1; QFileInfo::exists(candidat); ++n) {
        candidat = QDir(dossier).filePath(racine + QStringLiteral("_%1.db").arg(n));
    }
    return candidat;
}

bool ServiceRestauration::copier_atomiquement(const QString &source, const QString &destination,
                                               QString *motif) const
{
    QFile entree(source);
    if (!entree.open(QIODevice::ReadOnly)) {
        *motif = tr("Impossible de lire le fichier source : %1").arg(entree.errorString());
        return false;
    }
    QSaveFile sortie(destination);
    if (!sortie.open(QIODevice::WriteOnly)) {
        *motif = tr("Impossible de préparer le remplacement atomique : %1").arg(sortie.errorString());
        return false;
    }
    while (!entree.atEnd()) {
        const QByteArray bloc = entree.read(1024 * 1024);
        if (bloc.isEmpty() && entree.error() != QFile::NoError) {
            sortie.cancelWriting();
            *motif = tr("La lecture du fichier a échoué : %1").arg(entree.errorString());
            return false;
        }
        if (sortie.write(bloc) != bloc.size()) {
            sortie.cancelWriting();
            *motif = tr("L’écriture temporaire a échoué : %1").arg(sortie.errorString());
            return false;
        }
    }
    if (!sortie.commit()) {
        *motif = tr("Le remplacement atomique a échoué : %1").arg(sortie.errorString());
        return false;
    }
    return true;
}

bool ServiceRestauration::reouvrir_et_verifier(const QString &chemin, QString *motif)
{
    const Resultat ouverture = m_gestionnaire->ouvrir(chemin);
    if (!ouverture.est_succes()) {
        *motif = ouverture.message();
        return false;
    }
    if (m_gestionnaire->version_schema() != VERSION_SCHEMA_MAX) {
        *motif = tr("La base rouverte n’a pas atteint le schéma attendu %1.").arg(VERSION_SCHEMA_MAX);
        m_gestionnaire->fermer();
        return false;
    }
    int version = -1;
    if (!verifier_integrite(chemin, &version, motif) || version != VERSION_SCHEMA_MAX) {
        m_gestionnaire->fermer();
        return false;
    }
    return true;
}

Resultat ServiceRestauration::restaurer(const QString &chemin, bool autoriser_date_incertaine)
{
    m_derniere_copie_securite.clear();
    if (m_gestionnaire == nullptr || m_donnees == nullptr || !m_gestionnaire->base().isOpen()) {
        return Resultat::erreur(tr("La base courante ou le service de sauvegarde n’est pas disponible."));
    }
    const QString active = m_gestionnaire->base().databaseName();
    if (active.isEmpty() || active == QStringLiteral(":memory:")) {
        return Resultat::erreur(tr("Une base temporaire en mémoire ne peut pas être remplacée."));
    }
    if (chemin_normalise(active) == chemin_normalise(chemin)) {
        return Resultat::erreur(tr("Choisissez une copie différente de la base actuellement ouverte."));
    }

    const CopieSauvegarde candidate = inspecter(chemin);
    if (!candidate.compatible) {
        return Resultat::erreur(candidate.motif_refus.isEmpty()
                                    ? tr("La copie n’est pas compatible.") : candidate.motif_refus);
    }
    const QFileInfo source_info(chemin);
    const QFileInfo active_info(active);
    const bool dates_connues = source_info.lastModified().isValid()
                               && active_info.lastModified().isValid();
    if ((!dates_connues || source_info.lastModified() > active_info.lastModified())
        && !autoriser_date_incertaine) {
        return Resultat::erreur(!dates_connues
            ? tr("La date de la copie ou de la base est inconnue ; confirmez explicitement le risque.")
            : tr("La copie semble plus récente que la base courante ; confirmez explicitement le risque."));
    }

    const QFileInfo active_file(active);
    const QString temporaire = QDir(active_file.absolutePath()).filePath(
        QStringLiteral(".cashflood_restore_%1.partiel")
            .arg(QUuid::createUuid().toString(QUuid::WithoutBraces)));
    if (!QFile::copy(chemin, temporaire)) {
        return Resultat::erreur(tr("Impossible de préparer la copie temporaire de restauration."));
    }

    QString motif;
    bool preparation_ok = false;
    {
        GestionnaireBase stage;
        const Resultat ouverture = stage.ouvrir(temporaire); // migrations connues, sur staging uniquement
        if (!ouverture.est_succes()) {
            motif = ouverture.message();
        } else if (stage.version_schema() != VERSION_SCHEMA_MAX) {
            motif = tr("La copie préparée n’a pas été migrée vers le schéma attendu.");
        } else {
            stage.fermer();
            int version = -1;
            preparation_ok = verifier_integrite(temporaire, &version, &motif)
                             && version == VERSION_SCHEMA_MAX
                             && verifier_tables_v5(temporaire, &motif);
        }
    }
    if (!preparation_ok) {
        QFile::remove(temporaire);
        return Resultat::erreur(tr("La copie ne peut pas être préparée sans risque : %1").arg(motif));
    }

    const QString securite = chemin_copie_automatique();
    const Resultat sauvegarde = m_donnees->sauvegarder(securite);
    if (!sauvegarde.est_succes()) {
        QFile::remove(temporaire);
        return Resultat::erreur(tr("La copie de sécurité automatique a échoué : %1").arg(sauvegarde.message()));
    }
    const CopieSauvegarde verif_securite = inspecter(securite);
    if (!verif_securite.compatible || verif_securite.version_schema != VERSION_SCHEMA_MAX) {
        QFile::remove(temporaire);
        return Resultat::erreur(tr("La copie de sécurité automatique n’a pas passé la vérification : %1")
                                    .arg(verif_securite.motif_refus));
    }
    m_derniere_copie_securite = securite;

    m_gestionnaire->fermer();
    if (!copier_atomiquement(temporaire, active, &motif)) {
        QString reouverture;
        bool ancienne_base_rouverte = m_gestionnaire->base().isOpen();
        if (!ancienne_base_rouverte) {
            ancienne_base_rouverte = reouvrir_et_verifier(active, &reouverture);
        }
        QFile::remove(temporaire);
        if (!ancienne_base_rouverte) {
            return Resultat::erreur(
                tr("Le remplacement atomique a échoué et la base précédente n’a pas pu être rouverte. "
                   "Ne supprimez pas la copie de sécurité %1. Erreur de remplacement : %2 ; "
                   "erreur de réouverture : %3")
                    .arg(securite, motif, reouverture));
        }
        return Resultat::erreur(tr("Le remplacement a échoué ; la base précédente a été conservée et rouverte. %1")
                                    .arg(motif));
    }

    if (!reouvrir_et_verifier(active, &motif)) {
        QString erreur_retour;
        const bool retour_ecrit = copier_atomiquement(securite, active, &erreur_retour);
        QString erreur_ouverture_retour;
        const bool retour_ouvert = retour_ecrit && reouvrir_et_verifier(active, &erreur_ouverture_retour);
        if (retour_ouvert) {
            QFile::remove(temporaire);
            return Resultat::erreur(tr("La nouvelle copie n’a pas pu être rouverte ; la base précédente a été rétablie. Copie de sécurité : %1. Détail : %2")
                                        .arg(securite, motif));
        }
        return Resultat::erreur(tr("Échec de restauration et du retour arrière. Ne supprimez pas la copie de sécurité %1 ni le fichier temporaire %2. Détail restauration : %3 ; retour arrière : %4 %5")
                                    .arg(securite, temporaire, motif, erreur_retour,
                                         erreur_ouverture_retour));
    }

    if (m_transactions != nullptr) {
        m_transactions->oublier_transaction_annulable();
    }
    if (m_budgets != nullptr) {
        m_budgets->oublier_alertes();
    }
    QFile::remove(temporaire);
    emit donnees_restaurees();
    return Resultat::ok();
}
