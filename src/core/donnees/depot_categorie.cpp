// ----------------------------------------------------------------------------
// depot_categorie.cpp
// Rôle    : requêtes SQL de la table « categories ».
// Module  : M3 (catégories)          Exigences : EX-B1 · PQ-2 · PQ-5
// Auteur  : Stane                    Date : 30/11/2026
// Remarque: toutes les valeurs sont liées (RT-05) : aucun texte SQL n'est construit par
//           concaténation, ce qui protège les noms du type « L'Épargne ».
// ----------------------------------------------------------------------------
#include "depot_categorie.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <QtDebug>

#include "core/donnees/gestionnaire_base.h"
#include "core/texte.h"

namespace {

// Les cinq colonnes utiles sont lues dans le même ordre partout : une seule fonction
// de lecture évite que lister(), trouver() et trouver_divers() divergent un jour.
Categorie lire_categorie(const QSqlQuery &requete)
{
    Categorie categorie;
    categorie.id = requete.value(0).toInt();
    categorie.nom = requete.value(1).toString();
    categorie.est_systeme = requete.value(2).toBool();
    categorie.couleur = requete.value(3).toString();
    categorie.ordre = requete.value(4).toInt();
    return categorie;
}

const QString COLONNES_CATEGORIE =
    QStringLiteral("SELECT id, nom, est_systeme, couleur, ordre FROM categories");

// Une QString « nulle » (QString() par defaut dans une structure vide) est liee en NULL par
// Qt, alors que les colonnes sont NOT NULL : on ecrit une chaine vide a la place. Ce n'est
// pas une regle metier (le nom est valide par le service, RM-K1) mais une conversion
// objet -> ligne, donc la responsabilite du depot.
QString texte_non_nul(const QString &valeur)
{
    return valeur.isNull() ? QStringLiteral("") : valeur;
}

} // namespace

DepotCategorie::DepotCategorie(GestionnaireBase *base)
    : m_base(base)
{
    // Erreur de câblage dans main.cpp : on la signale, et chaque opération renverra une
    // valeur d'échec au lieu de faire planter l'application (RT-07 : pas d'exception).
    if (m_base == nullptr)
        qWarning() << "DepotCategorie construit sans GestionnaireBase : toutes les operations echoueront.";
}

QList<Categorie> DepotCategorie::lister() const
{
    QList<Categorie> categories;
    if (m_base == nullptr)
        return categories;

    // m_base->base() rend une copie de la connexion qu'on ne conserve pas : c'est la règle
    // du Dossier 02 (E12), elle évite l'avertissement « connection still in use » à la
    // fermeture. Le QSqlQuery est détruit en sortie de fonction, comme la copie.
    // Ordre d'affichage (schema v3), puis identifiant : deux categories peuvent avoir le meme
    // rang (base migree a la main) et doivent alors rester dans un ordre stable, sans quoi la
    // liste sauterait d'un affichage a l'autre.
    QSqlQuery requete(m_base->base());
    if (!requete.exec(COLONNES_CATEGORIE + QStringLiteral(" ORDER BY ordre, id"))) {
        qWarning() << "Lecture des categories impossible :" << requete.lastError().text();
        return categories;
    }

    while (requete.next())
        categories.append(lire_categorie(requete));

    return categories;
}

Categorie DepotCategorie::trouver(int id) const
{
    // Convention de la fiche M3 : une catégorie absente est signalée par id == 0.
    Categorie categorie;
    if (m_base == nullptr || id <= 0)
        return categorie;

    QSqlQuery requete(m_base->base());
    requete.prepare(COLONNES_CATEGORIE + QStringLiteral(" WHERE id = ?"));
    requete.addBindValue(id);
    if (!requete.exec()) {
        qWarning() << "Lecture de la categorie" << id << "impossible :" << requete.lastError().text();
        return categorie;
    }

    if (requete.next())
        categorie = lire_categorie(requete);

    return categorie;
}

Categorie DepotCategorie::trouver_divers() const
{
    Categorie categorie;
    if (m_base == nullptr)
        return categorie;

    // On cherche l'indicateur, pas le texte « Divers » : le nom pourra être traduit ou
    // modifié un jour, est_systeme non (fiche M3, piège 3).
    QSqlQuery requete(m_base->base());
    if (!requete.exec(COLONNES_CATEGORIE + QStringLiteral(" WHERE est_systeme = 1 ORDER BY id LIMIT 1"))) {
        qWarning() << "Lecture de la categorie systeme impossible :" << requete.lastError().text();
        return categorie;
    }

    if (requete.next())
        categorie = lire_categorie(requete);

    return categorie;
}

int DepotCategorie::inserer(const Categorie &categorie)
{
    if (m_base == nullptr)
        return 0;

    // La contrainte UNIQUE de la table ne replie que l'ASCII : « L'Épargne » et
    // « l'épargne » y passeraient tous les deux. On refuse donc ici, avec la meme regle que
    // le service, pour que la base ne puisse pas contenir deux fois le meme nom.
    if (nom_existe(texte_non_nul(categorie.nom))) {
        qWarning() << "Insertion de categorie refusee : le nom existe deja :" << categorie.nom;
        return 0;
    }

    QSqlQuery requete(m_base->base());
    // Le rang est calcule par la base, pas par l'appelant : dernier rang des categories de
    // l'utilisateur + 1. « Divers » porte un rang reserve tres grand (voir GestionnaireBase),
    // donc la nouvelle categorie se place avant elle, ou qu'on en soit.
    // est_systeme est écrit en dur à 0 : même si l'appelant a mis vrai dans la structure,
    // une catégorie créée par l'utilisateur n'est jamais la catégorie système.
    requete.prepare(QStringLiteral(
        "INSERT INTO categories (nom, est_systeme, couleur, ordre) "
        "VALUES (?, 0, ?, (SELECT COALESCE(MAX(ordre), 0) + 1 FROM categories "
        "                 WHERE est_systeme = 0))"));
    requete.addBindValue(texte_non_nul(categorie.nom));
    requete.addBindValue(texte_non_nul(categorie.couleur));

    if (!requete.exec()) {
        // Cas attendu : le nom existe déjà (colonne UNIQUE COLLATE NOCASE). Le service
        // devrait l'avoir détecté par nom_existe() et écrit un message clair.
        qWarning() << "Insertion de categorie impossible :" << requete.lastError().text();
        return 0;
    }

    const QVariant identifiant = requete.lastInsertId();
    return identifiant.isValid() ? identifiant.toInt() : 0;
}

bool DepotCategorie::mettre_a_jour(const Categorie &categorie)
{
    if (m_base == nullptr || categorie.id <= 0)
        return false;

    // Meme filet qu'a l'insertion : renommer ne doit pas creer de doublon.
    if (nom_existe(texte_non_nul(categorie.nom), categorie.id)) {
        qWarning() << "Mise a jour refusee : le nom existe deja :" << categorie.nom;
        return false;
    }

    QSqlQuery requete(m_base->base());
    // est_systeme n'est volontairement pas dans la requête : cet indicateur ne se modifie
    // pas par l'interface (RM-K1 : « Divers » ne peut être ni renommée ni supprimée).
    requete.prepare(QStringLiteral("UPDATE categories SET nom = ?, couleur = ? WHERE id = ?"));
    requete.addBindValue(texte_non_nul(categorie.nom));
    requete.addBindValue(texte_non_nul(categorie.couleur));
    requete.addBindValue(categorie.id);

    if (!requete.exec()) {
        qWarning() << "Mise a jour de la categorie" << categorie.id
                   << "impossible :" << requete.lastError().text();
        return false;
    }

    // Aucune ligne touchée = identifiant inconnu.
    return requete.numRowsAffected() > 0;
}

bool DepotCategorie::supprimer(int id)
{
    if (m_base == nullptr || id <= 0)
        return false;

    QSqlQuery requete(m_base->base());
    requete.prepare(QStringLiteral("DELETE FROM categories WHERE id = ?"));
    requete.addBindValue(id);

    if (!requete.exec()) {
        // Échec attendu : des transactions utilisent cette catégorie et la clé étrangère
        // est ON DELETE RESTRICT. Le service réaffecte d'abord les transactions à
        // « Divers », dans une seule transaction SQL (RM-K2, fiche M3 piège 1).
        qWarning() << "Suppression de la categorie" << id << "refusee :" << requete.lastError().text();
        return false;
    }

    return requete.numRowsAffected() > 0;
}

bool DepotCategorie::enregistrer_ordre(const QList<int> &ordre)
{
    if (m_base == nullptr || ordre.isEmpty())
        return true;   // rien a ecrire : ce n'est pas un echec

    QSqlQuery requete(m_base->base());
    if (!requete.prepare(QStringLiteral("UPDATE categories SET ordre = ? WHERE id = ?"))) {
        qWarning() << "Preparation de l'ordre des categories impossible :"
                   << requete.lastError().text();
        return false;
    }

    for (int rang = 0; rang < ordre.size(); ++rang) {
        requete.addBindValue(rang + 1);
        requete.addBindValue(ordre.at(rang));
        if (!requete.exec()) {
            qWarning() << "Enregistrement de l'ordre impossible :" << requete.lastError().text();
            return false;
        }
        // Un identifiant inconnu ne touche aucune ligne et n'est PAS une erreur : le service
        // vient de lire la liste, une categorie a pu disparaitre entre-temps. Signaler un
        // echec ici ferait echouer un deplacement que l'utilisateur n'a pas mal fait.
        requete.finish();
    }

    return true;
}

bool DepotCategorie::nom_existe(const QString &nom, int ignorer_id) const
{
    if (m_base == nullptr)
        return false;

    QSqlQuery requete(m_base->base());
    // « id <> ? » avec 0 n'ignore aucune ligne : les identifiants commencent à 1.
    requete.prepare(QStringLiteral("SELECT nom FROM categories WHERE id <> ?"));
    requete.addBindValue(ignorer_id);

    if (!requete.exec()) {
        qWarning() << "Verification du nom de categorie impossible :" << requete.lastError().text();
        return false;
    }

    // Comparaison en C++ et non en SQL : ni la casse NI les accents ne comptent (decision
    // de Stane du 02/12/2026). COLLATE NOCASE ne replie que l'ASCII, et
    // Qt::CaseInsensitive ne replie que la casse : aucune des deux ne convient. C'est
    // Texte::sans_casse_ni_accents() qui porte la regle, donc elle est la meme partout.
    const QString cible = Texte::sans_casse_ni_accents(nom);
    while (requete.next()) {
        if (Texte::sans_casse_ni_accents(requete.value(0).toString()) == cible)
            return true;
    }

    return false;
}
