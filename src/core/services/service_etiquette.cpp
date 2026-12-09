// ----------------------------------------------------------------------------
// service_etiquette.cpp
// Rôle    : implémentation de service_etiquette.h.
// Module  : BO-3 (sprint 08)   Auteur : Stane   Date : 13/12/2026
// ----------------------------------------------------------------------------
#include "service_etiquette.h"

#include "core/donnees/depot_etiquette.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/modele/palette_categories.h"

ServiceEtiquette::ServiceEtiquette(DepotEtiquette *depot, GestionnaireBase *gestionnaire,
                                   QObject *parent)
    : QObject(parent)
    , m_depot(depot)
    , m_gestionnaire(gestionnaire)
{
}

bool ServiceEtiquette::est_pret() const
{
    return m_depot != nullptr && m_gestionnaire != nullptr;
}

QList<Etiquette> ServiceEtiquette::lister() const
{
    return est_pret() ? m_depot->lister() : QList<Etiquette>();
}

QList<Etiquette> ServiceEtiquette::lister_avec_nombres() const
{
    return est_pret() ? m_depot->lister_avec_nombres() : QList<Etiquette>();
}

Etiquette ServiceEtiquette::trouver(int id) const
{
    return est_pret() ? m_depot->trouver(id) : Etiquette();
}

int ServiceEtiquette::nombre_transactions(int id) const
{
    return est_pret() ? m_depot->compter_transactions(id) : 0;
}

Resultat ServiceEtiquette::verifier_nom(const QString &nom, int ignorer_id,
                                        QString *nom_propre) const
{
    const QString propre = nom.trimmed();
    if (nom_propre != nullptr) {
        *nom_propre = propre;
    }

    // Un nom fait uniquement d'espaces est un nom vide : refus explicite, jamais
    // « étiquette sans nom » dans la liste.
    if (propre.isEmpty()) {
        return Resultat::erreur(tr("Le nom de l'étiquette est obligatoire."));
    }
    if (propre.size() > LONGUEUR_NOM_MAX) {
        return Resultat::erreur(
            tr("Le nom de l'étiquette ne doit pas dépasser %1 caractères.").arg(LONGUEUR_NOM_MAX));
    }
    if (m_depot->nom_existe(propre, ignorer_id)) {
        // Le message dit POURQUOI : « Maison » et « maison » sont le même nom pour un
        // être humain, et la base (COLLATE NOCASE) ne l'aurait pas vu.
        return Resultat::erreur(
            tr("Une étiquette porte déjà le nom « %1 » (les majuscules et les accents "
               "ne changent rien).")
                .arg(propre));
    }
    return Resultat::ok();
}

QStringList ServiceEtiquette::couleurs_prises() const
{
    QStringList prises;
    const QList<Etiquette> etiquettes = lister();
    for (const Etiquette &etiquette : etiquettes) {
        if (!etiquette.couleur.trimmed().isEmpty()) {
            prises.append(etiquette.couleur);
        }
    }
    return prises;
}

Resultat ServiceEtiquette::creer(const QString &nom, const QString &couleur)
{
    if (!est_pret()) {
        return Resultat::erreur(tr("Les étiquettes ne sont pas disponibles."));
    }

    QString propre;
    const Resultat nom_valide = verifier_nom(nom, 0, &propre);
    if (!nom_valide.est_succes()) {
        return nom_valide;
    }

    // PaletteCategories juge le FORMAT ; le service décide de ce qui est écrit. Une couleur
    // vide reçoit la première teinte libre : une étiquette sans couleur serait invisible
    // dans le tableau, et l'utilisateur croirait la fonction en panne.
    if (!PaletteCategories::est_acceptee(couleur)) {
        return Resultat::erreur(
            tr("La couleur « %1 » n'est pas valide : écrivez #RRGGBB.").arg(couleur.trimmed()));
    }
    const QString teinte = couleur.trimmed().isEmpty()
                               ? PaletteCategories::premiere_libre(couleurs_prises())
                               : PaletteCategories::normaliser(couleur);

    Etiquette etiquette;
    etiquette.nom = propre;
    etiquette.couleur = teinte;

    const int id = m_depot->inserer(etiquette);
    if (id <= 0) {
        return Resultat::erreur(tr("L'étiquette n'a pas pu être enregistrée."));
    }

    emit etiquettes_modifiees();
    return Resultat::ok(id);
}

Resultat ServiceEtiquette::renommer(int id, const QString &nom, const QString &couleur)
{
    if (!est_pret()) {
        return Resultat::erreur(tr("Les étiquettes ne sont pas disponibles."));
    }

    Etiquette etiquette = m_depot->trouver(id);
    if (etiquette.id == 0) {
        return Resultat::erreur(tr("Cette étiquette n'existe plus."));
    }

    QString propre;
    const Resultat nom_valide = verifier_nom(nom, id, &propre);
    if (!nom_valide.est_succes()) {
        return nom_valide;
    }

    if (!PaletteCategories::est_acceptee(couleur)) {
        return Resultat::erreur(
            tr("La couleur « %1 » n'est pas valide : rien n'a été modifié.")
                .arg(couleur.trimmed()));
    }

    etiquette.nom = propre;
    if (!couleur.trimmed().isEmpty()) {
        etiquette.couleur = PaletteCategories::normaliser(couleur);
    }
    // Une couleur vide laisse la couleur enregistrée : renommer ne recolore pas.

    if (!m_depot->mettre_a_jour(etiquette)) {
        return Resultat::erreur(tr("L'étiquette n'a pas pu être modifiée."));
    }

    emit etiquettes_modifiees();
    return Resultat::ok();
}

Resultat ServiceEtiquette::supprimer(int id)
{
    if (!est_pret()) {
        return Resultat::erreur(tr("Les étiquettes ne sont pas disponibles."));
    }

    const Etiquette etiquette = m_depot->trouver(id);
    if (etiquette.id == 0) {
        return Resultat::erreur(tr("Cette étiquette n'existe plus."));
    }
    if (etiquette.est_systeme) {
        return Resultat::erreur(tr("Cette étiquette est fournie avec l'application : "
                                   "elle ne peut pas être supprimée."));
    }

    // Une seule instruction, mais une transaction SQL quand même : si la cascade échouait,
    // on ne veut pas d'une étiquette à moitié déliée. Les opérations ne sont JAMAIS
    // touchées : la clé étrangère est sur la table de liaison, pas sur transactions.
    if (!m_gestionnaire->commencer()) {
        return Resultat::erreur(tr("La suppression n'a pas pu démarrer."));
    }
    if (!m_depot->supprimer(id)) {
        m_gestionnaire->annuler();
        return Resultat::erreur(tr("L'étiquette n'a pas pu être supprimée."));
    }
    if (!m_gestionnaire->valider()) {
        m_gestionnaire->annuler();
        return Resultat::erreur(tr("La suppression n'a pas pu être terminée."));
    }

    emit etiquettes_modifiees();
    return Resultat::ok();
}

Resultat ServiceEtiquette::affecter(int transaction_id, const QList<int> &etiquettes)
{
    if (!est_pret()) {
        return Resultat::erreur(tr("Les étiquettes ne sont pas disponibles."));
    }
    if (transaction_id <= 0) {
        return Resultat::erreur(tr("L'opération n'existe pas."));
    }

    // Aucun contrôle d'existence n'est refait ici : le dialogue vient de lire les
    // étiquettes, et une étiquette supprimée entre-temps est simplement ignorée par le
    // dépôt. Un refus global ferait perdre l'enregistrement de l'opération pour rien.
    if (!m_gestionnaire->commencer()) {
        return Resultat::erreur(tr("Les étiquettes n'ont pas pu être enregistrées."));
    }
    if (!m_depot->definir_etiquettes(transaction_id, etiquettes)) {
        m_gestionnaire->annuler();
        return Resultat::erreur(tr("Les étiquettes n'ont pas pu être enregistrées."));
    }
    if (!m_gestionnaire->valider()) {
        m_gestionnaire->annuler();
        return Resultat::erreur(tr("Les étiquettes n'ont pas pu être enregistrées."));
    }

    emit etiquettes_modifiees();
    return Resultat::ok();
}

QList<int> ServiceEtiquette::etiquettes_de(int transaction_id) const
{
    return est_pret() ? m_depot->etiquettes_de(transaction_id) : QList<int>();
}

QStringList ServiceEtiquette::noms_de(int transaction_id) const
{
    QStringList noms;
    if (!est_pret()) {
        return noms;
    }

    const QList<Etiquette> toutes = m_depot->lister();
    const QList<int> ids = m_depot->etiquettes_de(transaction_id);
    for (const Etiquette &etiquette : toutes) {
        if (ids.contains(etiquette.id)) {
            noms.append(etiquette.nom);
        }
    }
    return noms;
}
