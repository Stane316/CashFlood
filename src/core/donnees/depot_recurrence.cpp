#include "depot_recurrence.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <QtDebug>
#include "core/donnees/gestionnaire_base.h"

namespace {
QString periode_texte(PeriodeRecurrence p)
{ return p == PeriodeRecurrence::Mensuelle ? QStringLiteral("mensuel") : QStringLiteral("hebdomadaire"); }
QString type_texte(TypeTransaction t)
{ return t == TypeTransaction::revenu ? QStringLiteral("revenu") : QStringLiteral("depense"); }
QString date_texte(const QDate &d) { return d.isValid() ? d.toString(Qt::ISODate) : QString(); }
Recurrence lire(QSqlQuery &q)
{
    Recurrence r;
    r.id = q.value(0).toInt(); r.nom = q.value(1).toString();
    r.type = q.value(2).toString() == QStringLiteral("revenu") ? TypeTransaction::revenu : TypeTransaction::depense;
    r.montant_cents = q.value(3).toLongLong(); r.compte_id = q.value(4).toInt(); r.categorie_id = q.value(5).toInt();
    r.periode = q.value(6).toString() == QStringLiteral("hebdomadaire") ? PeriodeRecurrence::Hebdomadaire : PeriodeRecurrence::Mensuelle;
    if (!q.value(7).isNull()) r.jour_du_mois = q.value(7).toInt();
    if (!q.value(8).isNull()) r.jour_de_semaine = q.value(8).toInt();
    r.date_debut = QDate::fromString(q.value(9).toString(), Qt::ISODate);
    r.date_fin = QDate::fromString(q.value(10).toString(), Qt::ISODate);
    r.actif = q.value(11).toBool(); r.derniere_generation = QDate::fromString(q.value(12).toString(), Qt::ISODate);
    r.note = q.value(13).toString(); return r;
}
const QString COLS = QStringLiteral("id, nom, type, montant_cents, compte_id, categorie_id, periode, jour_du_mois, jour_de_semaine, date_debut, date_fin, actif, derniere_generation, note");
}

DepotRecurrence::DepotRecurrence(GestionnaireBase *base) : m_base(base) {}

QList<Recurrence> DepotRecurrence::lister() const
{
    QList<Recurrence> out; if (!m_base) return out;
    QSqlQuery q(m_base->base());
    if (!q.exec(QStringLiteral("SELECT ") + COLS + QStringLiteral(" FROM recurrences ORDER BY actif DESC, nom COLLATE NOCASE, id"))) { qWarning() << q.lastError().text(); return out; }
    while (q.next()) {
        out.append(lire(q));
    }
    return out;
}

Recurrence DepotRecurrence::trouver(int id) const
{
    Recurrence out; if (!m_base || id <= 0) return out;
    QSqlQuery q(m_base->base()); q.prepare(QStringLiteral("SELECT ") + COLS + QStringLiteral(" FROM recurrences WHERE id = ?")); q.addBindValue(id);
    if (q.exec() && q.next()) {
        out = lire(q);
    }
    return out;
}

int DepotRecurrence::inserer(const Recurrence &r)
{
    if (!m_base) return 0;
    QSqlQuery q(m_base->base());
    q.prepare(QStringLiteral("INSERT INTO recurrences (nom,type,montant_cents,compte_id,categorie_id,periode,jour_du_mois,jour_de_semaine,date_debut,date_fin,actif,derniere_generation,note) VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?)"));
    q.addBindValue(r.nom); q.addBindValue(type_texte(r.type)); q.addBindValue(r.montant_cents); q.addBindValue(r.compte_id); q.addBindValue(r.categorie_id); q.addBindValue(periode_texte(r.periode));
    q.addBindValue(r.periode == PeriodeRecurrence::Mensuelle ? QVariant(r.jour_du_mois) : QVariant());
    q.addBindValue(r.periode == PeriodeRecurrence::Hebdomadaire ? QVariant(r.jour_de_semaine) : QVariant());
    q.addBindValue(date_texte(r.date_debut)); q.addBindValue(r.date_fin.isValid() ? QVariant(date_texte(r.date_fin)) : QVariant());
    q.addBindValue(r.actif ? 1 : 0); q.addBindValue(r.derniere_generation.isValid() ? QVariant(date_texte(r.derniere_generation)) : QVariant()); q.addBindValue(r.note.isNull() ? QStringLiteral("") : r.note);
    if (!q.exec()) { qWarning() << "Insertion recurrence:" << q.lastError().text(); return 0; }
    return q.lastInsertId().toInt();
}

bool DepotRecurrence::mettre_a_jour(const Recurrence &r)
{
    if (!m_base || r.id <= 0) return false;
    QSqlQuery q(m_base->base());
    q.prepare(QStringLiteral("UPDATE recurrences SET nom=?,type=?,montant_cents=?,compte_id=?,categorie_id=?,periode=?,jour_du_mois=?,jour_de_semaine=?,date_debut=?,date_fin=?,actif=?,note=? WHERE id=?"));
    q.addBindValue(r.nom); q.addBindValue(type_texte(r.type)); q.addBindValue(r.montant_cents); q.addBindValue(r.compte_id); q.addBindValue(r.categorie_id); q.addBindValue(periode_texte(r.periode));
    q.addBindValue(r.periode == PeriodeRecurrence::Mensuelle ? QVariant(r.jour_du_mois) : QVariant());
    q.addBindValue(r.periode == PeriodeRecurrence::Hebdomadaire ? QVariant(r.jour_de_semaine) : QVariant());
    q.addBindValue(date_texte(r.date_debut)); q.addBindValue(r.date_fin.isValid() ? QVariant(date_texte(r.date_fin)) : QVariant()); q.addBindValue(r.actif ? 1 : 0); q.addBindValue(r.note.isNull() ? QStringLiteral("") : r.note); q.addBindValue(r.id);
    return q.exec() && q.numRowsAffected() > 0;
}

bool DepotRecurrence::supprimer(int id)
{
    if (!m_base || id <= 0) return false;
    QSqlQuery q(m_base->base()); q.prepare(QStringLiteral("DELETE FROM recurrences WHERE id=?")); q.addBindValue(id);
    return q.exec() && q.numRowsAffected() > 0;
}

bool DepotRecurrence::definir_actif(int id, bool actif)
{
    if (!m_base || id <= 0) return false;
    QSqlQuery q(m_base->base()); q.prepare(QStringLiteral("UPDATE recurrences SET actif=? WHERE id=?")); q.addBindValue(actif ? 1 : 0); q.addBindValue(id);
    return q.exec() && q.numRowsAffected() > 0;
}

bool DepotRecurrence::definir_derniere_generation(int id, const QDate &date)
{
    if (!m_base || id <= 0 || !date.isValid()) return false;
    QSqlQuery q(m_base->base()); q.prepare(QStringLiteral("UPDATE recurrences SET derniere_generation=? WHERE id=?")); q.addBindValue(date_texte(date)); q.addBindValue(id);
    return q.exec() && q.numRowsAffected() > 0;
}

bool DepotRecurrence::reaffecter_categorie(int ancienne, int nouvelle)
{
    if (!m_base || ancienne <= 0 || nouvelle <= 0) return false;
    QSqlQuery q(m_base->base()); q.prepare(QStringLiteral("UPDATE recurrences SET categorie_id=? WHERE categorie_id=?")); q.addBindValue(nouvelle); q.addBindValue(ancienne); return q.exec();
}

int DepotRecurrence::compter() const
{
    if (!m_base) {
        return 0;
    }
    QSqlQuery q(m_base->base());
    return q.exec(QStringLiteral("SELECT COUNT(*) FROM recurrences")) && q.next() ? q.value(0).toInt() : 0;
}
