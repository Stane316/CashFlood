// ----------------------------------------------------------------------------
// service_categorie.cpp
// Rôle    : RM-K1 (nom et unicité) et suppression sûre des catégories (M3, étapes S1-S3, S6).
// Module  : M3 (catégories)   Auteur : Stane (reprise de la tâche de Kiri — D8)   Date : 01/12/2026
// ----------------------------------------------------------------------------
#include "service_categorie.h"

#include "core/donnees/depot_categorie.h"

ServiceCategorie::ServiceCategorie(DepotCategorie *depot, QObject *parent)
    : QObject(parent)
    , m_depot(depot)
{
}

QList<Categorie> ServiceCategorie::lister() const
{
    return m_depot->lister();
}

Categorie ServiceCategorie::divers() const
{
    return m_depot->trouver_divers();
}

Resultat ServiceCategorie::verifier_nom(const QString &nom, int ignorer_id, QString *nom_propre) const
{
    // RM-K1 : les espaces de debut et de fin sont retires AVANT toute autre verification,
    // sinon «  Transport  » passerait pour un nom different de « Transport ».
    const QString propre = nom.trimmed();

    if (propre.isEmpty())
        return Resultat::erreur(tr("Le nom de la catégorie est obligatoire."));

    if (propre.size() > LONGUEUR_NOM_MAX)
        return Resultat::erreur(tr("Le nom ne peut pas dépasser 40 caractères."));

    // Unicite sans tenir compte de la casse NI des accents : c'est le depot qui compare en
    // C++ (COLLATE NOCASE de SQLite ne connait que l'ASCII, donc « Éducation » et
    // « éducation » y seraient deux noms differents).
    if (m_depot->nom_existe(propre, ignorer_id))
        return Resultat::erreur(tr("Cette catégorie existe déjà."));

    *nom_propre = propre;
    return Resultat::ok();
}

Resultat ServiceCategorie::creer(const QString &nom, const QString &couleur)
{
    QString nom_propre;
    const Resultat controle = verifier_nom(nom, 0, &nom_propre);
    if (!controle.est_succes())
        return controle;

    Categorie categorie;
    categorie.nom = nom_propre;
    categorie.couleur = couleur;
    categorie.est_systeme = false;   // une categorie creee par l'utilisateur n'est jamais systeme

    const int identifiant = m_depot->inserer(categorie);
    if (identifiant <= 0)
        return Resultat::erreur(tr("Impossible d'enregistrer la catégorie."));

    emit categories_modifiees();
    return Resultat::ok(identifiant);
}

Resultat ServiceCategorie::renommer(int id, const QString &nom, const QString &couleur)
{
    const Categorie existante = m_depot->trouver(id);
    if (existante.id == 0)
        return Resultat::erreur(tr("Cette catégorie n'existe plus."));

    if (existante.est_systeme)
        return Resultat::erreur(tr("La catégorie « Divers » ne peut être ni renommée ni supprimée."));

    // ignorer_id = id : la categorie ne doit pas se voir elle-meme, sinon impossible de
    // changer la casse de son propre nom (piege 4).
    QString nom_propre;
    const Resultat controle = verifier_nom(nom, id, &nom_propre);
    if (!controle.est_succes())
        return controle;

    Categorie modifiee = existante;
    modifiee.nom = nom_propre;
    // Une couleur vide ne doit pas effacer celle qui est enregistree : l'interface passe un
    // texte vide par defaut, et renommer ne doit pas detruire le bonus de personnalisation.
    if (!couleur.isEmpty())
        modifiee.couleur = couleur;

    if (!m_depot->mettre_a_jour(modifiee))
        return Resultat::erreur(tr("Impossible d'enregistrer la catégorie."));

    emit categories_modifiees();
    return Resultat::ok();
}

Resultat ServiceCategorie::supprimer(int id)
{
    const Categorie existante = m_depot->trouver(id);
    if (existante.id == 0)
        return Resultat::erreur(tr("Cette catégorie n'existe plus."));

    if (existante.est_systeme)
        return Resultat::erreur(tr("La catégorie « Divers » ne peut être ni renommée ni supprimée."));

    // ETAPE S3 (a remplacer en S4) : RM-K2 demande de reaffecter les transactions a
    // « Divers » dans une seule transaction SQL, ce qui exige DepotTransaction (M4-D).
    // Tant que ce n'est pas fait, la table « transactions » porte ON DELETE RESTRICT : le
    // depot refuse la suppression d'une categorie utilisee, et le service traduit ce refus
    // en message. Rien n'est modifie dans ce cas : aucune transaction n'a ete ouverte.
    if (!m_depot->supprimer(id))
        return Resultat::erreur(tr("Cette catégorie est utilisée : elle ne peut pas être supprimée."));

    emit categories_modifiees();
    return Resultat::ok();
}
