#include "depot_objectif_epargne.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <QtDebug>

#include "core/donnees/gestionnaire_base.h"

namespace {
QString date_sql(const QDate &date)
{
    return date.isValid() ? date.toString(Qt::ISODate) : QString();
}
}

DepotObjectifEpargne::DepotObjectifEpargne(GestionnaireBase *gestionnaire)
    : m_gestionnaire(gestionnaire)
{
}

ObjectifEpargne DepotObjectifEpargne::lire_objectif(const QSqlQuery &q) const
{
    ObjectifEpargne o;
    o.id = q.value(0).toInt();
    o.nom = q.value(1).toString();
    o.montant_cible_cents = q.value(2).toLongLong();
    o.montant_epargne_cents = q.value(3).toLongLong();
    o.date_echeance = QDate::fromString(q.value(4).toString(), Qt::ISODate);
    o.date_creation = QDate::fromString(q.value(5).toString(), Qt::ISODate);
    o.cloture = q.value(6).toInt() != 0;
    o.note = q.value(7).toString();
    return o;
}

VersementEpargne DepotObjectifEpargne::lire_versement(const QSqlQuery &q) const
{
    VersementEpargne v;
    v.id = q.value(0).toInt();
    v.objectif_id = q.value(1).toInt();
    v.montant_cents = q.value(2).toLongLong();
    v.date = QDate::fromString(q.value(3).toString(), Qt::ISODate);
    v.note = q.value(4).toString();
    v.transaction_id = q.value(5).isNull() ? 0 : q.value(5).toInt();
    return v;
}

QList<ObjectifEpargne> DepotObjectifEpargne::lister() const
{
    QList<ObjectifEpargne> resultats;
    if (m_gestionnaire == nullptr) return resultats;
    QSqlQuery q(m_gestionnaire->base());
    if (!q.exec(QStringLiteral(
            "SELECT id, nom, montant_cible_cents, montant_epargne_cents, date_echeance, "
            "date_creation, cloture, note FROM objectifs_epargne "
            "ORDER BY cloture ASC, (date_echeance IS NULL) ASC, date_echeance ASC, id ASC"))) {
        qWarning() << "Lecture des objectifs d'épargne impossible:" << q.lastError().text();
        return resultats;
    }
    while (q.next()) resultats.append(lire_objectif(q));
    return resultats;
}

ObjectifEpargne DepotObjectifEpargne::trouver(int id) const
{
    ObjectifEpargne resultat;
    if (m_gestionnaire == nullptr || id <= 0) return resultat;
    QSqlQuery q(m_gestionnaire->base());
    q.prepare(QStringLiteral(
        "SELECT id, nom, montant_cible_cents, montant_epargne_cents, date_echeance, "
        "date_creation, cloture, note FROM objectifs_epargne WHERE id = ?"));
    q.addBindValue(id);
    if (q.exec() && q.next()) resultat = lire_objectif(q);
    else if (q.lastError().isValid()) qWarning() << "Lecture de l'objectif impossible:" << q.lastError().text();
    return resultat;
}

int DepotObjectifEpargne::compter() const
{
    if (m_gestionnaire == nullptr) return 0;
    QSqlQuery q(m_gestionnaire->base());
    if (!q.exec(QStringLiteral("SELECT COUNT(*) FROM objectifs_epargne")) || !q.next()) return 0;
    return q.value(0).toInt();
}

int DepotObjectifEpargne::inserer(const ObjectifEpargne &o)
{
    if (m_gestionnaire == nullptr) return 0;
    QSqlQuery q(m_gestionnaire->base());
    q.prepare(QStringLiteral(
        "INSERT INTO objectifs_epargne (nom, montant_cible_cents, montant_epargne_cents, "
        "date_echeance, date_creation, cloture, note) VALUES (?, ?, 0, ?, ?, ?, COALESCE(?, ''))"));
    q.addBindValue(o.nom);
    q.addBindValue(static_cast<qlonglong>(o.montant_cible_cents));
    q.addBindValue(o.date_echeance.isValid() ? QVariant(date_sql(o.date_echeance)) : QVariant());
    q.addBindValue(date_sql(o.date_creation.isValid() ? o.date_creation : QDate::currentDate()));
    q.addBindValue(o.cloture ? 1 : 0);
    q.addBindValue(o.note);
    if (!q.exec()) {
        qWarning() << "Création de l'objectif impossible:" << q.lastError().text();
        return 0;
    }
    return q.lastInsertId().toInt();
}

bool DepotObjectifEpargne::mettre_a_jour(const ObjectifEpargne &o)
{
    if (m_gestionnaire == nullptr || o.id <= 0) return false;
    QSqlQuery q(m_gestionnaire->base());
    q.prepare(QStringLiteral(
        "UPDATE objectifs_epargne SET nom = ?, montant_cible_cents = ?, date_echeance = ?, "
        "cloture = ?, note = COALESCE(?, '') WHERE id = ?"));
    q.addBindValue(o.nom);
    q.addBindValue(static_cast<qlonglong>(o.montant_cible_cents));
    q.addBindValue(o.date_echeance.isValid() ? QVariant(date_sql(o.date_echeance)) : QVariant());
    q.addBindValue(o.cloture ? 1 : 0);
    q.addBindValue(o.note);
    q.addBindValue(o.id);
    if (!q.exec()) {
        qWarning() << "Modification de l'objectif impossible:" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool DepotObjectifEpargne::mettre_a_jour_total(int objectif_id, qint64 total_cents)
{
    if (m_gestionnaire == nullptr || objectif_id <= 0 || total_cents < 0) return false;
    QSqlQuery q(m_gestionnaire->base());
    q.prepare(QStringLiteral("UPDATE objectifs_epargne SET montant_epargne_cents = ? WHERE id = ?"));
    q.addBindValue(static_cast<qlonglong>(total_cents));
    q.addBindValue(objectif_id);
    return q.exec() && q.numRowsAffected() > 0;
}

bool DepotObjectifEpargne::supprimer(int id)
{
    if (m_gestionnaire == nullptr || id <= 0) return false;
    QSqlQuery q(m_gestionnaire->base());
    q.prepare(QStringLiteral("DELETE FROM objectifs_epargne WHERE id = ?"));
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected() > 0;
}

QList<VersementEpargne> DepotObjectifEpargne::lister_versements(int objectif_id) const
{
    QList<VersementEpargne> resultats;
    if (m_gestionnaire == nullptr || objectif_id <= 0) return resultats;
    QSqlQuery q(m_gestionnaire->base());
    q.prepare(QStringLiteral(
        "SELECT id, objectif_id, montant_cents, date, note, transaction_id "
        "FROM versements_epargne WHERE objectif_id = ? ORDER BY date ASC, id ASC"));
    q.addBindValue(objectif_id);
    if (!q.exec()) {
        qWarning() << "Lecture des versements impossible:" << q.lastError().text();
        return resultats;
    }
    while (q.next()) resultats.append(lire_versement(q));
    return resultats;
}

int DepotObjectifEpargne::inserer_versement(const VersementEpargne &v)
{
    if (m_gestionnaire == nullptr) return 0;
    QSqlQuery q(m_gestionnaire->base());
    q.prepare(QStringLiteral(
        "INSERT INTO versements_epargne (objectif_id, montant_cents, date, note, transaction_id) "
        "VALUES (?, ?, ?, COALESCE(?, ''), ?)"));
    q.addBindValue(v.objectif_id);
    q.addBindValue(static_cast<qlonglong>(v.montant_cents));
    q.addBindValue(date_sql(v.date));
    q.addBindValue(v.note);
    q.addBindValue(v.transaction_id > 0 ? QVariant(v.transaction_id) : QVariant());
    if (!q.exec()) {
        qWarning() << "Création du versement impossible:" << q.lastError().text();
        return 0;
    }
    return q.lastInsertId().toInt();
}

int DepotObjectifEpargne::objectif_du_versement(int versement_id) const
{
    if (m_gestionnaire == nullptr || versement_id <= 0) return 0;
    QSqlQuery q(m_gestionnaire->base());
    q.prepare(QStringLiteral("SELECT objectif_id FROM versements_epargne WHERE id = ?"));
    q.addBindValue(versement_id);
    return q.exec() && q.next() ? q.value(0).toInt() : 0;
}

bool DepotObjectifEpargne::supprimer_versement(int versement_id)
{
    if (m_gestionnaire == nullptr || versement_id <= 0) return false;
    QSqlQuery q(m_gestionnaire->base());
    q.prepare(QStringLiteral("DELETE FROM versements_epargne WHERE id = ?"));
    q.addBindValue(versement_id);
    return q.exec() && q.numRowsAffected() > 0;
}
