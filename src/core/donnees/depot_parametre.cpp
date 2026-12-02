// ----------------------------------------------------------------------------
// depot_parametre.cpp
// Rôle    : requêtes SQL de la table « parametres ».
// Module  : M5 (budgets et réglages)   Auteur : Stane   Date : 01/12/2026
// ----------------------------------------------------------------------------
#include "depot_parametre.h"

#include <QDebug>
#include <QSqlError>
#include <QSqlQuery>

#include "core/donnees/gestionnaire_base.h"

namespace {

// Une QString « nulle » (QString() par defaut) est liee en NULL par Qt, alors que la colonne
// « valeur » est NOT NULL : l'ecriture echouerait en silence (definir() renverrait false).
// On ecrit une chaine vide a la place. C'est une conversion objet -> ligne, donc la
// responsabilite du depot -- meme traitement que dans DepotCategorie et DepotCompte.
QString texte_non_nul(const QString &valeur)
{
    return valeur.isNull() ? QStringLiteral("") : valeur;
}

} // namespace

DepotParametre::DepotParametre(GestionnaireBase *gestionnaire)
    : m_gestionnaire(gestionnaire)
{
}

QString DepotParametre::valeur(const QString &cle, const QString &defaut) const
{
    QSqlQuery requete(m_gestionnaire->base());
    requete.prepare(QStringLiteral("SELECT valeur FROM parametres WHERE cle = ?"));
    requete.addBindValue(cle);
    if (!requete.exec()) {
        qWarning() << "Lecture du reglage impossible :" << requete.lastError().text();
        return defaut;
    }
    // Pas de ligne = reglage jamais enregistre : ce n'est pas une erreur.
    return requete.next() ? requete.value(0).toString() : defaut;
}

bool DepotParametre::definir(const QString &cle, const QString &valeur)
{
    // INSERT OR REPLACE : une seule instruction qui cree la ligne ou remplace l'ancienne,
    // sans avoir a savoir si la cle existe deja. (La syntaxe "ON CONFLICT ... DO UPDATE"
    // demande une SQLite plus recente que celle de certains kits Qt : on l'evite.)
    QSqlQuery requete(m_gestionnaire->base());
    requete.prepare(QStringLiteral("INSERT OR REPLACE INTO parametres (cle, valeur) VALUES (?, ?)"));
    requete.addBindValue(texte_non_nul(cle));
    requete.addBindValue(texte_non_nul(valeur));
    if (!requete.exec()) {
        qWarning() << "Enregistrement du reglage impossible :" << requete.lastError().text();
        return false;
    }
    return true;
}
