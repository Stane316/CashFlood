// ----------------------------------------------------------------------------
// service_categorie.cpp
// Rôle    : RM-K1 (nom et unicité) et suppression sûre des catégories (M3, étapes S1-S3, S6).
// Module  : M3 (catégories)   Auteur : Stane (reprise de la tâche de Kiri — D8)   Date : 01/12/2026
// ----------------------------------------------------------------------------
#include "service_categorie.h"

#include "core/modele/palette_categories.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/depot_recurrence.h"
#include "core/donnees/gestionnaire_base.h"

ServiceCategorie::ServiceCategorie(DepotCategorie *depot, DepotTransaction *depot_transactions,
                                   GestionnaireBase *gestionnaire, QObject *parent)
    : QObject(parent)
    , m_depot(depot)
    , m_depot_transactions(depot_transactions)
    , m_gestionnaire(gestionnaire)
{
}

bool ServiceCategorie::est_pret() const
{
    return m_depot != nullptr && m_depot_transactions != nullptr && m_gestionnaire != nullptr;
}

QList<Categorie> ServiceCategorie::lister() const
{
    if (!est_pret()) {
        return QList<Categorie>();
    }

    return m_depot->lister();
}

Categorie ServiceCategorie::divers() const
{
    if (!est_pret()) {
        return Categorie();
    }

    return m_depot->trouver_divers();
}

int ServiceCategorie::nombre_transactions(int id) const
{
    if (!est_pret() || id <= 0) {
        return 0;
    }

    return m_depot_transactions->compter_par_categorie(id);
}

Resultat ServiceCategorie::verifier_nom(const QString &nom, int ignorer_id,
                                        QString *nom_propre) const
{
    // RM-K1 : les espaces de debut et de fin sont retires AVANT toute autre verification,
    // sinon «  Transport  » passerait pour un nom different de « Transport ».
    const QString propre = nom.trimmed();

    if (propre.isEmpty()) {
        return Resultat::erreur(tr("Le nom de la catégorie est obligatoire."));
    }

    if (propre.size() > LONGUEUR_NOM_MAX) {
        return Resultat::erreur(tr("Le nom ne peut pas dépasser 40 caractères."));
    }

    // Unicite sans tenir compte de la casse NI des accents : c'est le depot qui compare en
    // C++ (COLLATE NOCASE de SQLite ne connait que l'ASCII, donc « Éducation » et
    // « éducation » y seraient deux noms differents).
    if (m_depot->nom_existe(propre, ignorer_id)) {
        return Resultat::erreur(tr("Cette catégorie existe déjà."));
    }

    *nom_propre = propre;
    return Resultat::ok();
}

QStringList ServiceCategorie::couleurs_prises() const
{
    // BO-3 (CO-6) : ce que la palette doit eviter. Une couleur vide n'occupe rien : deux
    // categories sans couleur ne doivent pas etre comptees comme un doublon de « vide ».
    QStringList prises;
    const QList<Categorie> existantes = m_depot->lister();
    for (const Categorie &categorie : existantes) {
        if (!categorie.couleur.isEmpty()) {
            prises.append(categorie.couleur);
        }
    }
    return prises;
}

Resultat ServiceCategorie::creer(const QString &nom, const QString &couleur)
{
    if (!est_pret()) {
        return Resultat::erreur(tr("Le service des catégories n'est pas initialisé."));
    }

    QString nom_propre;
    const Resultat controle = verifier_nom(nom, 0, &nom_propre);
    if (!controle.est_succes()) {
        return controle;
    }

    // BO-3 (CO-5) : la couleur est verifiee AVANT toute ecriture. Un refus ici ne laisse
    // donc rien derriere lui — ni categorie a moitie creee, ni signal emis.
    if (!PaletteCategories::est_acceptee(couleur)) {
        return Resultat::erreur(
            tr("La couleur « %1 » n'est pas au format #RRGGBB.").arg(couleur));
    }

    // CO-6 : une couleur vide recoit la premiere teinte libre de la palette. C'est le service
    // qui decide, pas l'interface : un appel venu d'ailleurs obtient la meme couleur.
    QString couleur_propre = PaletteCategories::normaliser(couleur);
    if (couleur_propre.isEmpty()) {
        couleur_propre = PaletteCategories::premiere_libre(couleurs_prises());
    }

    Categorie categorie;
    categorie.nom = nom_propre;
    categorie.couleur = couleur_propre;
    categorie.est_systeme = false;   // une categorie creee par l'utilisateur n'est jamais systeme

    const int identifiant = m_depot->inserer(categorie);
    if (identifiant <= 0) {
        return Resultat::erreur(tr("Impossible d'enregistrer la catégorie."));
    }

    emit categories_modifiees();
    return Resultat::ok(identifiant);
}

Resultat ServiceCategorie::renommer(int id, const QString &nom, const QString &couleur)
{
    if (!est_pret()) {
        return Resultat::erreur(tr("Le service des catégories n'est pas initialisé."));
    }

    const Categorie existante = m_depot->trouver(id);
    if (existante.id == 0) {
        return Resultat::erreur(tr("Cette catégorie n'existe plus."));
    }

    if (existante.est_systeme) {
        return Resultat::erreur(
            tr("La catégorie « Divers » ne peut être ni renommée ni supprimée."));
    }

    // ignorer_id = id : la categorie ne doit pas se voir elle-meme, sinon impossible de
    // changer la casse de son propre nom (piege 4).
    QString nom_propre;
    const Resultat controle = verifier_nom(nom, id, &nom_propre);
    if (!controle.est_succes()) {
        return controle;
    }

    // BO-3 (CO-5) : meme regle qu'a la creation. Une couleur vide conserve celle qui est
    // enregistree (l'interface passe un texte vide par defaut : renommer ne doit pas effacer
    // le choix fait), une couleur valide est ecrite en minuscules, une couleur mal ecrite est
    // refusee sans rien modifier.
    if (!PaletteCategories::est_acceptee(couleur)) {
        return Resultat::erreur(
            tr("La couleur « %1 » n'est pas au format #RRGGBB.").arg(couleur));
    }

    Categorie modifiee = existante;
    modifiee.nom = nom_propre;
    const QString couleur_propre = PaletteCategories::normaliser(couleur);
    if (!couleur_propre.isEmpty()) {
        modifiee.couleur = couleur_propre;
    }

    if (!m_depot->mettre_a_jour(modifiee)) {
        return Resultat::erreur(tr("Impossible d'enregistrer la catégorie."));
    }

    emit categories_modifiees();
    return Resultat::ok();
}

Resultat ServiceCategorie::deplacer(int id, Sens sens)
{
    if (!est_pret()) {
        return Resultat::erreur(tr("Le service des catégories n'est pas initialisé."));
    }

    const Categorie existante = m_depot->trouver(id);
    if (existante.id == 0) {
        return Resultat::erreur(tr("Cette catégorie n'existe plus."));
    }

    if (existante.est_systeme) {
        return Resultat::erreur(tr(
            "La catégorie « Divers » ne peut pas être déplacée : elle reste toujours la "
                "dernière."));
    }

    // On ne réordonne QUE les catégories de l'utilisateur. « Divers » n'entre pas dans la
    // liste : son rang réservé la laisse en dernier, quoi qu'il arrive (voir GestionnaireBase).
    QList<int> ordre;
    int position = -1;
    const QList<Categorie> categories = m_depot->lister();
    for (const Categorie &categorie : categories) {
        if (categorie.est_systeme) {
            continue;
        }
        if (categorie.id == id) {
            position = ordre.size();
        }
        ordre.append(categorie.id);
    }

    if (position < 0) {
        return Resultat::erreur(tr("Cette catégorie n'existe plus."));
    }

    const int cible = (sens == Sens::monter) ? position - 1 : position + 1;
    if (cible < 0 || cible >= ordre.size()) {
        // Deja en bout de liste : rien a ecrire, rien a signaler. L'interface grise le bouton
        // dans ce cas ; le service ne fabrique pas une erreur pour un geste sans consequence.
        return Resultat::ok();
    }

    const int tampon = ordre.at(position);
    ordre[position] = ordre.at(cible);
    ordre[cible] = tampon;

    // Un rang est ecrit par categorie : plusieurs lignes, donc une transaction SQL (R-TX).
    if (!m_gestionnaire->commencer()) {
        return Resultat::erreur(tr("Impossible de démarrer le déplacement."));
    }

    if (!m_depot->enregistrer_ordre(ordre)) {
        m_gestionnaire->annuler();
        return Resultat::erreur(tr("Impossible d'enregistrer le nouvel ordre des catégories."));
    }

    if (!m_gestionnaire->valider()) {
        m_gestionnaire->annuler();
        return Resultat::erreur(tr("Impossible de terminer le déplacement."));
    }

    emit categories_modifiees();
    return Resultat::ok();
}

Resultat ServiceCategorie::supprimer(int id)
{
    if (!est_pret()) {
        return Resultat::erreur(tr("Le service des catégories n'est pas initialisé."));
    }

    const Categorie existante = m_depot->trouver(id);
    if (existante.id == 0) {
        return Resultat::erreur(tr("Cette catégorie n'existe plus."));
    }

    if (existante.est_systeme) {
        return Resultat::erreur(
            tr("La catégorie « Divers » ne peut être ni renommée ni supprimée."));
    }

    // S5, et c'est le point important : « Divers » est cherchée AVANT d'ouvrir quoi que ce
    // soit. Si elle manquait (base abîmée, réinitialisation à venir), on ne peut pas
    // réaffecter ; on refuse alors en n'ayant rien touché du tout. Refuser après avoir ouvert
    // la transaction marcherait aussi, mais laisserait croire que quelque chose a été tenté.
    const Categorie divers = m_depot->trouver_divers();
    if (divers.id == 0) {
        return Resultat::erreur(
            tr("La catégorie « Divers » est introuvable : les opérations de cette catégorie "
               "ne peuvent pas être déplacées."));
    }

    // S4 : une seule transaction SQL pour les deux écritures (RM-K2, R-TX). Entre le moment
    // où les opérations changent de catégorie et celui où la catégorie disparaît, personne ne
    // doit pouvoir lire un état intermédiaire.
    if (!m_gestionnaire->commencer()) {
        return Resultat::erreur(tr("Impossible de démarrer la suppression."));
    }

    // reaffecter_categorie() renvoie vrai même quand aucune opération n'est déplacée : une
    // catégorie vide doit pouvoir être supprimée (RM-K2). Un échec ici est une vraie erreur.
    if (!m_depot_transactions->reaffecter_categorie(id, divers.id)) {
        m_gestionnaire->annuler();
        return Resultat::erreur(tr("Impossible de déplacer les opérations de cette catégorie."));
    }

    if (m_depot_recurrence != nullptr
        && !m_depot_recurrence->reaffecter_categorie(id, divers.id)) {
        m_gestionnaire->annuler();
        return Resultat::erreur(tr("Impossible de déplacer les modèles de récurrence de cette catégorie."));
    }

    if (!m_depot->supprimer(id)) {
        // Les opérations viennent d'être déplacées : annuler les remet dans leur catégorie
        // d'origine, et la catégorie n'a pas été supprimée.
        m_gestionnaire->annuler();
        return Resultat::erreur(
            tr("Cette catégorie est utilisée : elle ne peut pas être supprimée."));
    }

    if (!m_gestionnaire->valider()) {
        m_gestionnaire->annuler();
        return Resultat::erreur(tr("Impossible de terminer la suppression."));
    }

    emit categories_modifiees();
    return Resultat::ok();
}
