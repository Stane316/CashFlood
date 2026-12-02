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
    requete.addBindValue(cle);
    requete.addBindValue(valeur);
    if (!requete.exec()) {
        qWarning() << "Enregistrement du reglage impossible :" << requete.lastError().text();
        return false;
    }
    return true;
}
