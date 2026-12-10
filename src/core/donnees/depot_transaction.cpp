// ----------------------------------------------------------------------------
// depot_transaction.cpp
// Rôle    : requêtes SQL de la table « transactions ».
// Module  : M4 (transactions)         Exigences : EX-T1 à T5 · EX-R2
// Auteur  : Fulbert                   Date : 02/12/2026
// Remarque: toutes les valeurs sont liées (RT-05) : aucun texte SQL n'est
//           construit par concaténation, ce qui protège les descriptions du
//           type « L'achat d'Élise ».
// ----------------------------------------------------------------------------
#include "depot_transaction.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>
#include <QtDebug>

#include "core/donnees/gestionnaire_base.h"

namespace {

// Les sept colonnes utiles sont lues dans le même ordre partout : une seule
// fonction de lecture évite que lister() et trouver() divergent un jour.
const QString COLONNES_TRANSACTION =
    QStringLiteral("SELECT id, compte_id, categorie_id, type, montant, "
                   "date_operation, description, recurrence_id, echeance FROM transactions");

Transaction lire_transaction(const QSqlQuery &requete)
{
    Transaction transaction;
    transaction.id = requete.value(0).toInt();
    transaction.compte_id = requete.value(1).toInt();
    transaction.categorie_id = requete.value(2).toInt();

    const QString type = requete.value(3).toString();
    transaction.type = (type == QStringLiteral("revenu"))
                           ? TypeTransaction::revenu
                           : TypeTransaction::depense;

    transaction.montant = requete.value(4).toLongLong();
    transaction.date_operation = QDate::fromString(requete.value(5).toString(), Qt::ISODate);
    transaction.description = requete.value(6).toString();
    transaction.recurrence_id = requete.value(7).isNull() ? 0 : requete.value(7).toInt();
    transaction.echeance = QDate::fromString(requete.value(8).toString(), Qt::ISODate);
    return transaction;
}

// Une QString « nulle » (QString() par défaut dans une structure vide) est liée
// en NULL par Qt, alors que les colonnes sont NOT NULL : on écrit une chaîne
// vide à la place. Ce n'est pas une règle métier (la description est facultative,
// RM-T3) mais une conversion objet -> ligne, donc la responsabilité du dépôt.
QString texte_non_nul(const QString &valeur)
{
    return valeur.isNull() ? QStringLiteral("") : valeur;
}

QString type_vers_texte(TypeTransaction type)
{
    return (type == TypeTransaction::revenu) ? QStringLiteral("revenu")
                                             : QStringLiteral("depense");
}

QString date_vers_texte(const QDate &date)
{
    return date.isValid() ? date.toString(Qt::ISODate) : QStringLiteral("");
}

// Ajoute une condition et sa valeur liée. Les morceaux de SQL sont fixes : la
// valeur ne devient jamais du texte SQL, même quand elle vient d'une saisie.
void ajouter_condition(QStringList &conditions,
                       QList<QVariant> &valeurs,
                       const QString &condition,
                       const QVariant &valeur)
{
    conditions.append(condition);
    valeurs.append(valeur);
}

} // namespace

DepotTransaction::DepotTransaction(GestionnaireBase *base)
    : m_base(base)
{
    // Erreur de câblage dans main.cpp : on la signale, et chaque opération
    // renverra une valeur d'échec au lieu de faire planter l'application
    // (RT-07 : pas d'exception).
    if (m_base == nullptr) {
        qWarning()
            << "DepotTransaction construit sans GestionnaireBase : toutes les operations "
                "echoueront.";
    }
}

QList<Transaction> DepotTransaction::lister(const FiltreTransactions &filtre,
                                             bool *lecture_reussie) const
{
    if (lecture_reussie) *lecture_reussie = false;
    QList<Transaction> transactions;
    if (m_base == nullptr) {
        return transactions;
    }

    QStringList conditions;
    QList<QVariant> valeurs;

    if (filtre.compte_id > 0) {
        ajouter_condition(conditions, valeurs, QStringLiteral("compte_id = ?"), filtre.compte_id);
    }
    if (filtre.categorie_id > 0) {
        ajouter_condition(conditions, valeurs, QStringLiteral("categorie_id = ?"),
                          filtre.categorie_id);
    }
    if (filtre.type != TypeFiltre::tous) {
        const TypeTransaction type = (filtre.type == TypeFiltre::revenu)
                                         ? TypeTransaction::revenu
                                         : TypeTransaction::depense;
        ajouter_condition(conditions, valeurs, QStringLiteral("type = ?"), type_vers_texte(type));
    }
    if (filtre.date_min.isValid()) {
        ajouter_condition(conditions, valeurs, QStringLiteral("date_operation >= ?"),
                          date_vers_texte(filtre.date_min));
    }
    if (filtre.date_max.isValid()) {
        ajouter_condition(conditions, valeurs, QStringLiteral("date_operation <= ?"),
                          date_vers_texte(filtre.date_max));
    }
    if (filtre.montant_min > 0) {
        ajouter_condition(conditions, valeurs, QStringLiteral("montant >= ?"), filtre.montant_min);
    }
    if (filtre.montant_max > 0) {
        ajouter_condition(conditions, valeurs, QStringLiteral("montant <= ?"), filtre.montant_max);
    }
    // Sprint 08 (BO-3) : filtre par etiquette. EXISTS et non JOIN : une operation qui porte
    // trois etiquettes ne doit pas apparaitre trois fois, et le filtre ne change rien d'autre
    // a la ligne rendue.
    if (filtre.etiquette_id > 0) {
        ajouter_condition(conditions, valeurs,
                          QStringLiteral("EXISTS (SELECT 1 FROM transaction_etiquettes te "
                                         "WHERE te.transaction_id = transactions.id "
                                         "AND te.etiquette_id = ?)"),
                          filtre.etiquette_id);
    }

    // Le texte est volontairement ignoré : il relève de M6, pas du socle M4.
    QString sql = COLONNES_TRANSACTION;
    if (!conditions.isEmpty()) {
        sql += QStringLiteral(" WHERE ") + conditions.join(QStringLiteral(" AND "));
    }
    sql += QStringLiteral(" ORDER BY date_operation DESC, id DESC");

    QSqlQuery requete(m_base->base());
    if (!requete.prepare(sql)) {
        qWarning() << "Preparation de la liste des transactions impossible :"
                   << requete.lastError().text();
        return transactions;
    }

    for (const QVariant &valeur : valeurs) {
        requete.addBindValue(valeur);
    }

    if (!requete.exec()) {
        qWarning() << "Lecture des transactions impossible :" << requete.lastError().text();
        return transactions;
    }

    while (requete.next()) {
        transactions.append(lire_transaction(requete));
    }
    if (requete.lastError().isValid()) {
        qWarning() << "Lecture partielle des transactions :" << requete.lastError().text();
        return QList<Transaction>();
    }

    // Sprint 08 : une seule requete pour toutes les liaisons de la liste lue.
    charger_etiquettes(transactions);
    if (lecture_reussie) *lecture_reussie = true;

    return transactions;
}

Transaction DepotTransaction::trouver(int id) const
{
    // Convention de la fiche M4 : une transaction absente est signalée par id == 0.
    Transaction transaction;
    if (m_base == nullptr || id <= 0) {
        return transaction;
    }

    QSqlQuery requete(m_base->base());
    if (!requete.prepare(COLONNES_TRANSACTION + QStringLiteral(" WHERE id = ?"))) {
        qWarning() << "Preparation de la lecture d'une transaction impossible :"
                   << requete.lastError().text();
        return transaction;
    }
    requete.addBindValue(id);

    if (!requete.exec()) {
        qWarning() << "Lecture de la transaction" << id << "impossible :"
                   << requete.lastError().text();
        return transaction;
    }

    if (requete.next()) {
        transaction = lire_transaction(requete);
        QList<Transaction> une;
        une.append(transaction);
        charger_etiquettes(une);
        transaction = une.first();
    }

    return transaction;
}

int DepotTransaction::inserer(const Transaction &transaction)
{
    if (m_base == nullptr) {
        return 0;
    }

    // RM-T2 : une transaction a toujours une date valide. Sans ce refus, date_vers_texte()
    // ecrirait une chaine vide et la ligne deviendrait invisible aux filtres de periode
    // (M5) sans qu'aucune erreur n'apparaisse : corruption silencieuse.
    if (!transaction.date_operation.isValid()) {
        qWarning() << "Insertion refusee : la date de la transaction n'est pas valide.";
        return 0;
    }

    QSqlQuery requete(m_base->base());
    if (!requete.prepare(QStringLiteral(
            "INSERT INTO transactions (compte_id, categorie_id, type, montant, "
            "date_operation, description, recurrence_id, echeance) VALUES (?, ?, ?, ?, ?, ?, ?, ?)"))) {
        qWarning() << "Preparation de l'insertion d'une transaction impossible :"
                   << requete.lastError().text();
        return 0;
    }

    requete.addBindValue(transaction.compte_id);
    requete.addBindValue(transaction.categorie_id);
    requete.addBindValue(type_vers_texte(transaction.type));
    requete.addBindValue(transaction.montant);
    requete.addBindValue(date_vers_texte(transaction.date_operation));
    requete.addBindValue(texte_non_nul(transaction.description));
    requete.addBindValue(transaction.recurrence_id > 0 ? QVariant(transaction.recurrence_id) : QVariant());
    requete.addBindValue(transaction.echeance.isValid() ? QVariant(date_vers_texte(transaction.echeance)) : QVariant());

    if (!requete.exec()) {
        // Cas attendus : compte ou catégorie inexistants, montant nul, type
        // inconnu. Le service doit avoir vérifié avant pour écrire un message
        // clair (RT-08) ; la base reste le dernier filet.
        qWarning() << "Insertion de transaction impossible :" << requete.lastError().text();
        return 0;
    }

    const QVariant identifiant = requete.lastInsertId();
    const int id = identifiant.isValid() ? identifiant.toInt() : 0;

    // Sprint 08 : l'identifiant n'existe qu'apres l'insertion, donc les etiquettes viennent
    // apres. Aucune transaction SQL n'est ouverte ici (R-TX) : c'est le service qui groupe.
    if (id > 0 && !transaction.etiquettes_ids.isEmpty()) {
        if (!ecrire_etiquettes(id, transaction.etiquettes_ids)) {
            return 0;   // mieux vaut ne pas rendre un identifiant a moitie etiquete
        }
    }
    return id;
}

int DepotTransaction::inserer_avec_identifiant(const Transaction &transaction)
{
    if (m_base == nullptr || transaction.id <= 0)
    {
        return 0;
    }

    // Meme garde que inserer() : une date invalide rendrait la ligne invisible aux filtres.
    if (!transaction.date_operation.isValid())
    {
        qWarning() << "Insertion refusee : la date de la transaction n'est pas valide.";
        return 0;
    }

    QSqlQuery requete(m_base->base());
    if (!requete.prepare(QStringLiteral(
            "INSERT INTO transactions (id, compte_id, categorie_id, type, montant, "
            "date_operation, description, recurrence_id, echeance) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)")))
    {
        qWarning() << "Preparation de la restauration d'une transaction impossible :"
                   << requete.lastError().text();
        return 0;
    }

    requete.addBindValue(transaction.id);
    requete.addBindValue(transaction.compte_id);
    requete.addBindValue(transaction.categorie_id);
    requete.addBindValue(type_vers_texte(transaction.type));
    requete.addBindValue(transaction.montant);
    requete.addBindValue(date_vers_texte(transaction.date_operation));
    requete.addBindValue(texte_non_nul(transaction.description));
    requete.addBindValue(transaction.recurrence_id > 0 ? QVariant(transaction.recurrence_id) : QVariant());
    requete.addBindValue(transaction.echeance.isValid() ? QVariant(date_vers_texte(transaction.echeance)) : QVariant());

    if (!requete.exec())
    {
        qWarning() << "Restauration d'une transaction impossible :" << requete.lastError().text();
        return 0;
    }

    // Sprint 08 : « Annuler » doit rendre l'operation TELLE QU'ELLE ETAIT, etiquettes
    // comprises -- sinon la restauration du sprint 07 deviendrait une perte silencieuse.
    if (!transaction.etiquettes_ids.isEmpty() && !ecrire_etiquettes(transaction.id,
                                                                   transaction.etiquettes_ids))
    {
        return 0;
    }

    return transaction.id;
}

bool DepotTransaction::mettre_a_jour(const Transaction &transaction)
{
    if (m_base == nullptr || transaction.id <= 0) {
        return false;
    }

    // Meme raison qu'a l'insertion : on ne remplace pas une date valide par une chaine vide.
    if (!transaction.date_operation.isValid()) {
        qWarning() << "Mise a jour refusee : la date de la transaction n'est pas valide.";
        return false;
    }

    QSqlQuery requete(m_base->base());
    // cree_le n'est volontairement pas dans la requête : seule la date de
    // dernière modification change (RM-T4).
    if (!requete.prepare(QStringLiteral(
            "UPDATE transactions SET compte_id = ?, categorie_id = ?, type = ?, "
            "montant = ?, date_operation = ?, description = ?, "
            "modifie_le = CURRENT_TIMESTAMP WHERE id = ?"))) {
        qWarning() << "Preparation de la mise a jour d'une transaction impossible :"
                   << requete.lastError().text();
        return false;
    }

    requete.addBindValue(transaction.compte_id);
    requete.addBindValue(transaction.categorie_id);
    requete.addBindValue(type_vers_texte(transaction.type));
    requete.addBindValue(transaction.montant);
    requete.addBindValue(date_vers_texte(transaction.date_operation));
    requete.addBindValue(texte_non_nul(transaction.description));
    requete.addBindValue(transaction.id);

    if (!requete.exec()) {
        qWarning() << "Mise a jour de la transaction" << transaction.id
                   << "impossible :" << requete.lastError().text();
        return false;
    }

    // Aucune ligne touchée = identifiant inconnu (piège 4 de la fiche M4).
    if (requete.numRowsAffected() <= 0) {
        return false;
    }

    // Sprint 08 : la structure fait foi, y compris quand elle ne porte aucune etiquette
    // (c'est ainsi qu'on en retire une). Une operation modifiee sans liste vide garde donc
    // ses etiquettes ; le dialogue envoie toujours la selection complete.
    return ecrire_etiquettes(transaction.id, transaction.etiquettes_ids);
}

void DepotTransaction::charger_etiquettes(QList<Transaction> &transactions) const
{
    if (transactions.isEmpty() || m_base == nullptr) {
        return;
    }

    // Une seule requete, puis une distribution en memoire : c'est la difference entre
    // 1 requete et 500 sur un tableau plein.
    QHash<int, QList<int> > liaisons;
    QSqlQuery requete(m_base->base());
    if (!requete.exec(QStringLiteral(
            "SELECT te.transaction_id, te.etiquette_id FROM transaction_etiquettes te "
            "JOIN etiquettes e ON e.id = te.etiquette_id "
            "ORDER BY e.ordre ASC, e.id ASC"))) {
        qWarning() << "Lecture des etiquettes des transactions impossible :"
                   << requete.lastError().text();
        return;
    }
    while (requete.next()) {
        liaisons[requete.value(0).toInt()].append(requete.value(1).toInt());
    }

    for (Transaction &transaction : transactions) {
        transaction.etiquettes_ids = liaisons.value(transaction.id, QList<int>());
    }
}

bool DepotTransaction::ecrire_etiquettes(int transaction_id, const QList<int> &etiquettes)
{
    if (m_base == nullptr || transaction_id <= 0) {
        return false;
    }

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
        QSqlQuery ajout(m_base->base());
        if (!ajout.prepare(QStringLiteral(
                "INSERT OR IGNORE INTO transaction_etiquettes (transaction_id, etiquette_id) "
                "VALUES (?, ?)"))) {
            return false;
        }
        ajout.addBindValue(transaction_id);
        ajout.addBindValue(id);
        if (!ajout.exec()) {
            // Etiquette supprimee entre-temps : on ignore cette liaison-la, pas les autres.
            qWarning() << "Liaison d'etiquette ignoree :" << ajout.lastError().text();
        }
    }
    return true;
}

bool DepotTransaction::supprimer(int id)
{
    if (m_base == nullptr || id <= 0) {
        return false;
    }

    QSqlQuery requete(m_base->base());
    if (!requete.prepare(QStringLiteral("DELETE FROM transactions WHERE id = ?"))) {
        qWarning() << "Preparation de la suppression d'une transaction impossible :"
                   << requete.lastError().text();
        return false;
    }
    requete.addBindValue(id);

    if (!requete.exec()) {
        qWarning() << "Suppression de la transaction" << id << "impossible :"
                   << requete.lastError().text();
        return false;
    }

    return requete.numRowsAffected() > 0;
}

int DepotTransaction::compter_par_compte(int compte_id) const
{
    if (m_base == nullptr || compte_id <= 0) {
        return 0;
    }

    QSqlQuery requete(m_base->base());
    if (!requete.prepare(QStringLiteral(
            "SELECT COUNT(*) FROM transactions WHERE compte_id = ?"))) {
        qWarning() << "Preparation du comptage par compte impossible :"
                   << requete.lastError().text();
        return 0;
    }
    requete.addBindValue(compte_id);

    if (!requete.exec() || !requete.next()) {
        qWarning() << "Comptage des transactions du compte" << compte_id
                   << "impossible :" << requete.lastError().text();
        return 0;
    }

    return requete.value(0).toInt();
}

int DepotTransaction::compter_par_categorie(int categorie_id) const
{
    if (m_base == nullptr || categorie_id <= 0) {
        return 0;
    }

    QSqlQuery requete(m_base->base());
    if (!requete.prepare(QStringLiteral(
            "SELECT COUNT(*) FROM transactions WHERE categorie_id = ?"))) {
        qWarning() << "Preparation du comptage par categorie impossible :"
                   << requete.lastError().text();
        return 0;
    }
    requete.addBindValue(categorie_id);

    if (!requete.exec() || !requete.next()) {
        qWarning() << "Comptage des transactions de la categorie" << categorie_id
                   << "impossible :" << requete.lastError().text();
        return 0;
    }

    return requete.value(0).toInt();
}

bool DepotTransaction::reaffecter_categorie(int ancienne_categorie_id,
                                             int nouvelle_categorie_id)
{
    if (m_base == nullptr || ancienne_categorie_id <= 0 || nouvelle_categorie_id <= 0) {
        return false;
    }

    QSqlQuery requete(m_base->base());
    if (!requete.prepare(QStringLiteral(
            "UPDATE transactions SET categorie_id = ? WHERE categorie_id = ?"))) {
        qWarning() << "Preparation de la reaffectation de categorie impossible :"
                   << requete.lastError().text();
        return false;
    }
    requete.addBindValue(nouvelle_categorie_id);
    requete.addBindValue(ancienne_categorie_id);

    if (!requete.exec()) {
        qWarning() << "Reaffectation de la categorie" << ancienne_categorie_id
                   << "vers" << nouvelle_categorie_id << "impossible :"
                   << requete.lastError().text();
        return false;
    }

    // true même si numRowsAffected() == 0 : une catégorie vide doit pouvoir être
    // supprimée sans que le service croie à un échec (RM-K2).
    return true;
}

qint64 DepotTransaction::somme(int compte_id, TypeTransaction type) const
{
    if (m_base == nullptr || compte_id <= 0) {
        return 0;
    }

    QSqlQuery requete(m_base->base());
    // COALESCE évite le NULL renvoyé par SUM sur aucune ligne (piège 3).
    if (!requete.prepare(QStringLiteral(
            "SELECT COALESCE(SUM(montant), 0) FROM transactions "
            "WHERE compte_id = ? AND type = ?"))) {
        qWarning() << "Preparation de la somme par compte impossible :"
                   << requete.lastError().text();
        return 0;
    }
    requete.addBindValue(compte_id);
    requete.addBindValue(type_vers_texte(type));

    if (!requete.exec() || !requete.next()) {
        qWarning() << "Somme des transactions du compte" << compte_id
                   << "impossible :" << requete.lastError().text();
        return 0;
    }

    return requete.value(0).toLongLong();
}

qint64 DepotTransaction::total_depenses(const QList<int> &categories_ids,
                                        const QDate &debut,
                                        const QDate &fin,
                                        bool *lecture_reussie) const
{
    if (lecture_reussie) *lecture_reussie = false;
    // Attendu par M5 : une liste vide vaut 0 sans requête; cette lecture est valide.
    if (categories_ids.isEmpty()) {
        if (lecture_reussie) *lecture_reussie = true;
        return 0;
    }
    if (m_base == nullptr) return 0;

    QStringList placeholders;
    QList<QVariant> valeurs;
    for (int i = 0; i < categories_ids.size(); ++i) {
        placeholders.append(QStringLiteral("?"));
        valeurs.append(categories_ids.at(i));
    }

    QString sql = QStringLiteral(
        "SELECT COALESCE(SUM(montant), 0) FROM transactions "
        "WHERE type = ? AND categorie_id IN (") +
        placeholders.join(QStringLiteral(", ")) + QStringLiteral(")");
    valeurs.prepend(type_vers_texte(TypeTransaction::depense));

    // Les dates invalides sont traitées comme des bornes absentes, comme dans
    // lister() : le service M5 fournit normalement une période valide.
    if (debut.isValid()) {
        sql += QStringLiteral(" AND date_operation >= ?");
        valeurs.append(date_vers_texte(debut));
    }
    if (fin.isValid()) {
        sql += QStringLiteral(" AND date_operation <= ?");
        valeurs.append(date_vers_texte(fin));
    }

    QSqlQuery requete(m_base->base());
    if (!requete.prepare(sql)) {
        qWarning() << "Preparation du total des depenses impossible :"
                   << requete.lastError().text();
        return 0;
    }

    for (const QVariant &valeur : valeurs) {
        requete.addBindValue(valeur);
    }

    if (!requete.exec() || !requete.next()) {
        qWarning() << "Calcul du total des depenses impossible :"
                   << requete.lastError().text();
        return 0;
    }

    if (requete.lastError().isValid()) return 0;
    if (lecture_reussie) *lecture_reussie = true;
    return requete.value(0).toLongLong();
}

qint64 DepotTransaction::total_depenses_periode(const QDate &debut, const QDate &fin,
                                                  bool *lecture_reussie) const
{
    if (lecture_reussie) *lecture_reussie = false;
    if (m_base == nullptr) {
        return 0;
    }

    QString sql = QStringLiteral(
        "SELECT COALESCE(SUM(montant), 0) FROM transactions WHERE type = ?");
    QList<QVariant> valeurs;
    valeurs.append(type_vers_texte(TypeTransaction::depense));
    if (debut.isValid()) {
        sql += QStringLiteral(" AND date_operation >= ?");
        valeurs.append(debut.toString(Qt::ISODate));
    }
    if (fin.isValid()) {
        sql += QStringLiteral(" AND date_operation <= ?");
        valeurs.append(fin.toString(Qt::ISODate));
    }

    QSqlQuery requete(m_base->base());
    if (!requete.prepare(sql)) {
        return 0;
    }
    for (const QVariant &valeur : valeurs) {
        requete.addBindValue(valeur);
    }
    if (!requete.exec() || !requete.next()) {
        return 0;
    }
    if (requete.lastError().isValid()) return 0;
    if (lecture_reussie) *lecture_reussie = true;
    return requete.value(0).toLongLong();
}

QList<QPair<int, qint64> > DepotTransaction::totaux_par_categorie(const QDate &debut,
                                                                 const QDate &fin,
                                                                 bool *lecture_reussie) const
{
    if (lecture_reussie) *lecture_reussie = false;
    QList<QPair<int, qint64> > totaux;
    if (m_base == nullptr) {
        return totaux;
    }

    // GROUP BY plutot qu'une requete par categorie : sur 5 000 transactions, c'est la
    // difference entre un affichage instantane et une page qui « mouline » (S9b exige < 200 ms).
    QString sql = QStringLiteral(
        "SELECT categorie_id, COALESCE(SUM(montant), 0) FROM transactions "
        "WHERE type = ? AND categorie_id <> 0");
    QList<QVariant> valeurs;
    valeurs.append(type_vers_texte(TypeTransaction::depense));
    if (debut.isValid()) {
        sql += QStringLiteral(" AND date_operation >= ?");
        valeurs.append(debut.toString(Qt::ISODate));
    }
    if (fin.isValid()) {
        sql += QStringLiteral(" AND date_operation <= ?");
        valeurs.append(fin.toString(Qt::ISODate));
    }
    sql += QStringLiteral(" GROUP BY categorie_id ORDER BY 2 DESC, 1 ASC");

    QSqlQuery requete(m_base->base());
    if (!requete.prepare(sql)) {
        return totaux;
    }
    for (const QVariant &valeur : valeurs) {
        requete.addBindValue(valeur);
    }
    if (!requete.exec()) {
        return totaux;
    }
    while (requete.next()) {
        totaux.append(qMakePair(requete.value(0).toInt(), requete.value(1).toLongLong()));
    }
    // SQLite peut échouer pendant next() après avoir déjà renvoyé des lignes : ne jamais
    // présenter ce résultat partiel comme complet.
    if (requete.lastError().isValid()) {
        return QList<QPair<int, qint64> >();
    }
    if (lecture_reussie) *lecture_reussie = true;
    return totaux;
}

// S10 : lecture groupée en une requête, uniquement les dépenses et bornes inclusives.
bool DepotTransaction::depenses_par_jour(const QDate &debut, const QDate &fin,
                                         QList<DepenseJour> *resultats) const
{
    if (!resultats) {
        return false;
    }
    resultats->clear();
    if (!m_base || !debut.isValid() || !fin.isValid() || debut > fin) {
        return false;
    }
    QSqlQuery requete(m_base->base());
    if (!requete.prepare(QStringLiteral(
            "SELECT date_operation, SUM(montant), COUNT(*) FROM transactions "
            "WHERE type = 'depense' AND date_operation >= ? AND date_operation <= ? "
            "GROUP BY date_operation ORDER BY date_operation"))) {
        return false;
    }
    requete.addBindValue(debut.toString(Qt::ISODate));
    requete.addBindValue(fin.toString(Qt::ISODate));
    if (!requete.exec()) {
        return false;
    }
    QList<DepenseJour> lignes;
    while (requete.next()) {
        DepenseJour ligne;
        ligne.date = QDate::fromString(requete.value(0).toString(), Qt::ISODate);
        ligne.montant = requete.value(1).toLongLong();
        ligne.nombre = requete.value(2).toInt();
        if (!ligne.date.isValid() || ligne.montant <= 0 || ligne.nombre <= 0) {
            return false;
        }
        lignes.append(ligne);
    }
    if (requete.lastError().isValid()) {
        return false;
    }
    *resultats = lignes;
    return true;
}

// Une seule requête pour le calendrier ET les analyses (noms joints, aucune lecture N+1).
bool DepotTransaction::activites_par_jour(const QDate &debut, const QDate &fin,
                                          QList<ActiviteJour> *resultats) const
{
    if (!resultats) {
        return false;
    }
    resultats->clear();
    if (!m_base || !debut.isValid() || !fin.isValid() || debut > fin) {
        return false;
    }
    QSqlQuery requete(m_base->base());
    if (!requete.prepare(QStringLiteral(
        "SELECT t.date_operation, t.categorie_id, c.nom, t.type, SUM(t.montant), COUNT(*) "
        "FROM transactions t LEFT JOIN categories c ON c.id = t.categorie_id "
        "WHERE t.date_operation >= ? AND t.date_operation <= ? "
        "GROUP BY t.date_operation, t.categorie_id, c.nom, t.type "
        "ORDER BY t.date_operation, t.categorie_id, t.type"))) {
        return false;
    }
    requete.addBindValue(debut.toString(Qt::ISODate));
    requete.addBindValue(fin.toString(Qt::ISODate));
    if (!requete.exec()) {
        return false;
    }
    QList<ActiviteJour> lignes;
    while (requete.next()) {
        ActiviteJour ligne;
        ligne.date = QDate::fromString(requete.value(0).toString(), Qt::ISODate);
        ligne.categorie_id = requete.value(1).toInt();
        ligne.categorie_nom = requete.value(2).toString();
        ligne.type = requete.value(3).toString() == QStringLiteral("revenu")
                         ? TypeTransaction::revenu : TypeTransaction::depense;
        ligne.montant = requete.value(4).toLongLong();
        ligne.nombre = requete.value(5).toInt();
        if (!ligne.date.isValid() || ligne.montant <= 0 || ligne.nombre <= 0) {
            return false;
        }
        lignes.append(ligne);
    }
    if (requete.lastError().isValid()) {
        return false;
    }
    *resultats = lignes;
    return true;
}
