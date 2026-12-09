// ----------------------------------------------------------------------------
// depot_etiquette.cpp
// Rôle    : implémentation de depot_etiquette.h (schéma v4).
// Module  : BO-3 (sprint 08)   Auteur : Stane   Date : 13/12/2026
// ----------------------------------------------------------------------------
#include "depot_etiquette.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>
#include <QtDebug>

#include "core/donnees/gestionnaire_base.h"
#include "core/texte.h"

namespace {

// Les quatre colonnes utiles, lues dans le même ordre partout : une seule fonction de
// lecture évite que lister() et trouver() divergent un jour.
const QString COLONNES_ETIQUETTE =
    QStringLiteral("SELECT id, nom, couleur, ordre, est_systeme FROM etiquettes");

Etiquette lire_etiquette(const QSqlQuery &requete)
{
    Etiquette etiquette;
    etiquette.id = requete.value(0).toInt();
    etiquette.nom = requete.value(1).toString();
    etiquette.couleur = requete.value(2).toString();
    etiquette.ordre = requete.value(3).toInt();
    etiquette.est_systeme = requete.value(4).toInt() != 0;
    return etiquette;
}

} // namespace

DepotEtiquette::DepotEtiquette(GestionnaireBase *base)
    : m_base(base)
{
    if (m_base == nullptr) {
        qWarning() << "DepotEtiquette construit sans GestionnaireBase : toutes les operations "
                      "echoueront.";
    }
}

bool DepotEtiquette::tables_presentes() const
{
    if (m_base == nullptr) {
        return false;
    }
    QSqlQuery requete(m_base->base());
    if (!requete.exec(QStringLiteral(
            "SELECT COUNT(*) FROM sqlite_master WHERE type = 'table' "
            "AND name IN ('etiquettes', 'transaction_etiquettes')"))) {
        return false;
    }
    return requete.next() && requete.value(0).toInt() == 2;
}

QList<Etiquette> DepotEtiquette::lister() const
{
    QList<Etiquette> etiquettes;
    if (m_base == nullptr) {
        return etiquettes;
    }

    QSqlQuery requete(m_base->base());
    if (!requete.exec(COLONNES_ETIQUETTE
                      + QStringLiteral(" ORDER BY ordre ASC, id ASC"))) {
        qWarning() << "Lecture des etiquettes impossible :" << requete.lastError().text();
        return etiquettes;
    }
    while (requete.next()) {
        etiquettes.append(lire_etiquette(requete));
    }
    return etiquettes;
}

QList<Etiquette> DepotEtiquette::lister_avec_nombres() const
{
    QList<Etiquette> etiquettes = lister();
    if (etiquettes.isEmpty() || m_base == nullptr) {
        return etiquettes;
    }

    // Un seul comptage groupé, puis un remplissage en mémoire : le gestionnaire affiche
    // douze nombres sans douze requêtes.
    QHash<int, int> nombres;
    QSqlQuery requete(m_base->base());
    if (requete.exec(QStringLiteral(
            "SELECT etiquette_id, COUNT(*) FROM transaction_etiquettes GROUP BY etiquette_id"))) {
        while (requete.next()) {
            nombres.insert(requete.value(0).toInt(), requete.value(1).toInt());
        }
    }
    else {
        qWarning() << "Comptage des etiquettes impossible :" << requete.lastError().text();
    }

    for (Etiquette &etiquette : etiquettes) {
        etiquette.utilisations = nombres.value(etiquette.id, 0);
    }
    return etiquettes;
}

Etiquette DepotEtiquette::trouver(int id) const
{
    Etiquette etiquette;
    if (m_base == nullptr || id <= 0) {
        return etiquette;
    }

    QSqlQuery requete(m_base->base());
    if (!requete.prepare(COLONNES_ETIQUETTE + QStringLiteral(" WHERE id = ?"))) {
        qWarning() << "Preparation de la lecture d'une etiquette impossible :"
                   << requete.lastError().text();
        return etiquette;
    }
    requete.addBindValue(id);
    if (requete.exec() && requete.next()) {
        etiquette = lire_etiquette(requete);
    }
    return etiquette;
}

bool DepotEtiquette::nom_existe(const QString &nom, int ignorer_id) const
{
    // Comparaison en C++ (accents compris) : voir core/texte.h. Une étiquette n'est
    // jamais « la même » qu'une autre à cause d'un accent.
    const QList<Etiquette> toutes = lister();
    for (const Etiquette &etiquette : toutes) {
        if (etiquette.id == ignorer_id) {
            continue;
        }
        if (Texte::egales_sans_casse_ni_accents(etiquette.nom, nom)) {
            return true;
        }
    }
    return false;
}

int DepotEtiquette::inserer(const Etiquette &etiquette)
{
    if (m_base == nullptr || etiquette.nom.trimmed().isEmpty()) {
        return 0;
    }

    // Rang : dernier rang des étiquettes existantes + 1. Calculé ici et pas dans le
    // service : c'est une donnée de stockage, pas une règle que l'utilisateur comprendrait.
    int rang = 1;
    {
        QSqlQuery maxi(m_base->base());
        if (maxi.exec(QStringLiteral("SELECT COALESCE(MAX(ordre), 0) FROM etiquettes"))
            && maxi.next()) {
            rang = maxi.value(0).toInt() + 1;
        }
    }

    QSqlQuery requete(m_base->base());
    if (!requete.prepare(QStringLiteral(
            "INSERT INTO etiquettes (nom, couleur, ordre, est_systeme) VALUES (?, ?, ?, 0)"))) {
        qWarning() << "Preparation de l'insertion d'une etiquette impossible :"
                   << requete.lastError().text();
        return 0;
    }
    requete.addBindValue(etiquette.nom);
    requete.addBindValue(etiquette.couleur);
    requete.addBindValue(rang);

    if (!requete.exec()) {
        qWarning() << "Insertion d'etiquette impossible :" << requete.lastError().text();
        return 0;
    }
    const QVariant identifiant = requete.lastInsertId();
    return identifiant.isValid() ? identifiant.toInt() : 0;
}

bool DepotEtiquette::mettre_a_jour(const Etiquette &etiquette)
{
    if (m_base == nullptr || etiquette.id <= 0) {
        return false;
    }

    QSqlQuery requete(m_base->base());
    if (!requete.prepare(QStringLiteral(
            "UPDATE etiquettes SET nom = ?, couleur = ? WHERE id = ?"))) {
        qWarning() << "Preparation de la mise a jour d'une etiquette impossible :"
                   << requete.lastError().text();
        return false;
    }
    requete.addBindValue(etiquette.nom);
    requete.addBindValue(etiquette.couleur);
    requete.addBindValue(etiquette.id);

    if (!requete.exec()) {
        qWarning() << "Mise a jour de l'etiquette" << etiquette.id << "impossible :"
                   << requete.lastError().text();
        return false;
    }
    return requete.numRowsAffected() > 0;
}

bool DepotEtiquette::supprimer(int id)
{
    if (m_base == nullptr || id <= 0) {
        return false;
    }

    QSqlQuery requete(m_base->base());
    if (!requete.prepare(QStringLiteral("DELETE FROM etiquettes WHERE id = ?"))) {
        qWarning() << "Preparation de la suppression d'une etiquette impossible :"
                   << requete.lastError().text();
        return false;
    }
    requete.addBindValue(id);

    if (!requete.exec()) {
        qWarning() << "Suppression de l'etiquette" << id << "impossible :"
                   << requete.lastError().text();
        return false;
    }
    return requete.numRowsAffected() > 0;
}

int DepotEtiquette::compter_transactions(int etiquette_id) const
{
    if (m_base == nullptr || etiquette_id <= 0) {
        return 0;
    }

    QSqlQuery requete(m_base->base());
    if (!requete.prepare(QStringLiteral(
            "SELECT COUNT(*) FROM transaction_etiquettes WHERE etiquette_id = ?"))) {
        return 0;
    }
    requete.addBindValue(etiquette_id);
    if (requete.exec() && requete.next()) {
        return requete.value(0).toInt();
    }
    return 0;
}

QList<int> DepotEtiquette::etiquettes_de(int transaction_id) const
{
    QList<int> identifiants;
    if (m_base == nullptr || transaction_id <= 0) {
        return identifiants;
    }

    QSqlQuery requete(m_base->base());
    if (!requete.prepare(QStringLiteral(
            "SELECT te.etiquette_id FROM transaction_etiquettes te "
            "JOIN etiquettes e ON e.id = te.etiquette_id "
            "WHERE te.transaction_id = ? ORDER BY e.ordre ASC, e.id ASC"))) {
        return identifiants;
    }
    requete.addBindValue(transaction_id);
    if (!requete.exec()) {
        qWarning() << "Lecture des etiquettes d'une transaction impossible :"
                   << requete.lastError().text();
        return identifiants;
    }
    while (requete.next()) {
        identifiants.append(requete.value(0).toInt());
    }
    return identifiants;
}

QHash<int, QList<int> > DepotEtiquette::toutes_les_liaisons() const
{
    QHash<int, QList<int> > liaisons;
    if (m_base == nullptr) {
        return liaisons;
    }

    QSqlQuery requete(m_base->base());
    if (!requete.exec(QStringLiteral(
            "SELECT te.transaction_id, te.etiquette_id FROM transaction_etiquettes te "
            "JOIN etiquettes e ON e.id = te.etiquette_id "
            "ORDER BY e.ordre ASC, e.id ASC"))) {
        qWarning() << "Lecture des liaisons impossible :" << requete.lastError().text();
        return liaisons;
    }
    while (requete.next()) {
        liaisons[requete.value(0).toInt()].append(requete.value(1).toInt());
    }
    return liaisons;
}

bool DepotEtiquette::definir_etiquettes(int transaction_id, const QList<int> &etiquettes)
{
    if (m_base == nullptr || transaction_id <= 0) {
        return false;
    }

    // On retire tout, puis on repose : c'est la seule façon d'être sûr qu'une étiquette
    // décochée disparaisse vraiment. L'appelant (ServiceEtiquette) a ouvert la transaction
    // SQL, donc un échec au milieu ne laisse jamais l'opération sans étiquettes.
    {
        QSqlQuery retrait(m_base->base());
        if (!retrait.prepare(
                QStringLiteral("DELETE FROM transaction_etiquettes WHERE transaction_id = ?"))) {
            return false;
        }
        retrait.addBindValue(transaction_id);
        if (!retrait.exec()) {
            qWarning() << "Retrait des etiquettes impossible :" << retrait.lastError().text();
            return false;
        }
    }

    for (int id : etiquettes) {
        if (id <= 0) {
            continue;
        }
        if (!lier(transaction_id, id) && id > 0) {
            // Une étiquette supprimée entre-temps : on continue, elle n'existe plus et
            // l'utilisateur ne peut pas l'avoir cochée sciemment.
            continue;
        }
    }
    return true;
}

bool DepotEtiquette::lier(int transaction_id, int etiquette_id)
{
    if (m_base == nullptr || transaction_id <= 0 || etiquette_id <= 0) {
        return false;
    }

    QSqlQuery requete(m_base->base());
    // OR IGNORE : réaffecter deux fois la même étiquette n'est pas une faute.
    if (!requete.prepare(QStringLiteral(
            "INSERT OR IGNORE INTO transaction_etiquettes (transaction_id, etiquette_id) "
            "VALUES (?, ?)"))) {
        return false;
    }
    requete.addBindValue(transaction_id);
    requete.addBindValue(etiquette_id);
    if (!requete.exec()) {
        qWarning() << "Liaison etiquette impossible :" << requete.lastError().text();
        return false;
    }
    return true;
}

bool DepotEtiquette::delier(int transaction_id, int etiquette_id)
{
    if (m_base == nullptr || transaction_id <= 0 || etiquette_id <= 0) {
        return false;
    }

    QSqlQuery requete(m_base->base());
    if (!requete.prepare(QStringLiteral(
            "DELETE FROM transaction_etiquettes WHERE transaction_id = ? AND etiquette_id = ?"))) {
        return false;
    }
    requete.addBindValue(transaction_id);
    requete.addBindValue(etiquette_id);
    if (!requete.exec()) {
        qWarning() << "Deliaison etiquette impossible :" << requete.lastError().text();
        return false;
    }
    return true;
}
