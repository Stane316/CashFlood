// ----------------------------------------------------------------------------
// depot_compte.cpp
// Rôle : implémentation de DepotCompte (voir depot_compte.h).
// Module : M2 (comptes), étage D    Exigences : EX-C1 à EX-C5
// Auteur : Fulbert                  Date : 30/11/2026
// ----------------------------------------------------------------------------
#include "depot_compte.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <QtDebug>

#include "core/donnees/gestionnaire_base.h"
#include "core/texte.h"

namespace {

// Colonnes lues, dans l'ordre attendu par lire_compte(). Une seule liste pour lister() et
// trouver() : si une colonne change, il n'y a qu'un endroit à corriger.
const char COLONNES_COMPTE[] = "id, nom, solde_initial, ordre";

// Construit un Compte à partir de la ligne courante d'une requête (colonnes COLONNES_COMPTE).
Compte lire_compte(const QSqlQuery &requete)
{
    Compte compte;
    compte.id = requete.value(0).toInt();
    compte.nom = requete.value(1).toString();
    compte.solde_initial = requete.value(2).toLongLong(); // qint64 : jamais de double (RT-01)
    compte.ordre = requete.value(3).toInt();
    return compte;
}

// Une QString « nulle » est liée en NULL par Qt, alors que « nom » est NOT NULL : on écrit
// une chaîne vide à la place. Conversion objet -> ligne, donc responsabilité du dépôt.
QString texte_non_nul(const QString &valeur)
{
    return valeur.isNull() ? QStringLiteral("") : valeur;
}

// Journalise l'échec d'une requête (RT-08) : le texte du pilote dit la règle violée.
void signaler_echec(const char *action, const QSqlQuery &requete)
{
    qWarning() << "DepotCompte :" << action << "impossible :" << requete.lastError().text();
}

} // namespace

DepotCompte::DepotCompte(GestionnaireBase *gestionnaire)
    : m_gestionnaire(gestionnaire)
{
}

QList<Compte> DepotCompte::lister() const
{
    QList<Compte> comptes;

    QSqlQuery requete(m_gestionnaire->base());
    // « id » en second critère : deux comptes de même ordre (ne devrait pas arriver) restent
    // dans un ordre stable.
    const QString sql = QStringLiteral("SELECT %1 FROM comptes ORDER BY ordre ASC, id ASC")
                            .arg(QLatin1String(COLONNES_COMPTE));
    if (!requete.exec(sql)) {
        signaler_echec("lecture des comptes", requete);
        return comptes;
    }

    while (requete.next()) {
        comptes.append(lire_compte(requete));
    }

    return comptes;
}

Compte DepotCompte::trouver(int id) const
{
    QSqlQuery requete(m_gestionnaire->base());
    const QString sql = QStringLiteral("SELECT %1 FROM comptes WHERE id = ?")
                            .arg(QLatin1String(COLONNES_COMPTE));
    if (!requete.prepare(sql)) {
        signaler_echec("préparation de la recherche d'un compte", requete);
        return Compte();
    }
    requete.addBindValue(id);

    if (!requete.exec()) {
        signaler_echec("recherche d'un compte", requete);
        return Compte();
    }

    // Aucune ligne : on renvoie un Compte neuf, dont id vaut 0 (« pas enregistré »).
    if (!requete.next()) {
        return Compte();
    }

    return lire_compte(requete);
}

int DepotCompte::inserer(const Compte &compte)
{
    QSqlQuery requete(m_gestionnaire->base());
    // cree_le n'est pas cité : la base le remplit toute seule (valeur par défaut).
    if (!requete.prepare(QStringLiteral("INSERT INTO comptes (nom, solde_initial, ordre) "
                                        "VALUES (?, ?, ?)"))) {
        signaler_echec("préparation de l'insertion d'un compte", requete);
        return 0;
    }
    // La contrainte UNIQUE de la table ne replie que l'ASCII : on refuse donc ici, avec la
    // règle commune du projet (casse et accents ignorés, cf. core/texte.h).
    if (nom_existe(texte_non_nul(compte.nom))) {
        qWarning() << "DepotCompte : insertion refusee, le nom existe deja :" << compte.nom;
        return 0;
    }

    requete.addBindValue(texte_non_nul(compte.nom));
    requete.addBindValue(compte.solde_initial);
    requete.addBindValue(compte.ordre);

    // Échec typique : nom déjà pris (UNIQUE). Le service vérifie avant ; la base est le filet.
    if (!requete.exec()) {
        signaler_echec("insertion d'un compte", requete);
        return 0;
    }

    return requete.lastInsertId().toInt();
}

bool DepotCompte::mettre_a_jour(const Compte &compte)
{
    QSqlQuery requete(m_gestionnaire->base());
    // Volontairement : ni « ordre » ni « cree_le » dans la requête (piège 1 de la fiche M2).
    if (!requete.prepare(QStringLiteral("UPDATE comptes SET nom = ?, solde_initial = ? "
                                        "WHERE id = ?"))) {
        signaler_echec("préparation de la modification d'un compte", requete);
        return false;
    }
    // Même filet qu'à l'insertion : renommer ne doit pas créer de doublon.
    if (nom_existe(texte_non_nul(compte.nom), compte.id)) {
        qWarning() << "DepotCompte : mise a jour refusee, le nom existe deja :" << compte.nom;
        return false;
    }

    requete.addBindValue(texte_non_nul(compte.nom));
    requete.addBindValue(compte.solde_initial);
    requete.addBindValue(compte.id);

    if (!requete.exec()) {
        signaler_echec("modification d'un compte", requete);
        return false;
    }

    // Aucune ligne touchée = le compte n'existe pas (ou plus) : ce n'est pas un succès.
    return requete.numRowsAffected() > 0;
}

bool DepotCompte::supprimer(int id)
{
    QSqlQuery requete(m_gestionnaire->base());
    if (!requete.prepare(QStringLiteral("DELETE FROM comptes WHERE id = ?"))) {
        signaler_echec("préparation de la suppression d'un compte", requete);
        return false;
    }
    requete.addBindValue(id);

    // Pas de DELETE sur les transactions ici : la clé étrangère en CASCADE s'en charge (D-07).
    if (!requete.exec()) {
        signaler_echec("suppression d'un compte", requete);
        return false;
    }

    return requete.numRowsAffected() > 0;
}

bool DepotCompte::enregistrer_ordre(const QList<int> &ids)
{
    QSqlQuery requete(m_gestionnaire->base());
    if (!requete.prepare(QStringLiteral("UPDATE comptes SET ordre = ? WHERE id = ?"))) {
        signaler_echec("préparation de l'enregistrement de l'ordre", requete);
        return false;
    }

    // Pas de transaction ici (R-TX) : si une ligne échoue en cours de route, le service
    // annule le tout avec GestionnaireBase::annuler().
    int ordre = 1;
    for (int id : ids) {
        requete.addBindValue(ordre);
        requete.addBindValue(id);

        if (!requete.exec()) {
            signaler_echec("enregistrement de l'ordre", requete);
            return false;
        }

        // Un identifiant inconnu ne touche aucune ligne : on le signale plutôt que l'ignorer.
        if (requete.numRowsAffected() == 0) {
            qWarning() << "DepotCompte : enregistrer_ordre, compte inconnu :" << id;
            return false;
        }

        ++ordre;
    }

    return true;
}

bool DepotCompte::nom_existe(const QString &nom, int ignorer_id) const
{
    QSqlQuery requete(m_gestionnaire->base());
    // On lit tous les noms et on compare en C++ : ni la casse NI les accents ne comptent
    // (décision de Stane du 02/12/2026), ce que ni le LIKE de SQLite ni Qt::CaseInsensitive
    // ne savent faire seuls. Il y a peu de comptes : relire la liste est sans coût.
    if (!requete.exec(QStringLiteral("SELECT id, nom FROM comptes"))) {
        signaler_echec("vérification d'un nom de compte", requete);
        return false;
    }

    while (requete.next()) {
        const int id_existant = requete.value(0).toInt();
        if (id_existant == ignorer_id) {
            continue;
        }

        if (Texte::egales_sans_casse_ni_accents(requete.value(1).toString(), nom)) {
            return true;
        }
    }

    return false;
}
