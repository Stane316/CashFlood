// ----------------------------------------------------------------------------
// depot_transaction.h
// Rôle    : accès SQL à la table « transactions ».
// Module  : M4 (transactions)         Exigences : EX-T1 à T5 · EX-R2
// Auteur  : Fulbert                   Date : 02/12/2026
// Remarque: aucune règle métier ici (RM-T1 à RM-T4) : elles appartiennent à
//           ServiceTransaction. Un dépôt n'ouvre JAMAIS de transaction SQL
//           (règle R-TX) : c'est le service qui groupe les opérations avec
//           GestionnaireBase::commencer() / valider() / annuler().
// ----------------------------------------------------------------------------
#ifndef DEPOT_TRANSACTION_H
#define DEPOT_TRANSACTION_H

#include <QDate>
#include <QPair>
#include <QList>

#include "core/modele/depense_jour.h"
#include "core/modele/activite_jour.h"
#include "core/modele/filtre_transactions.h"
#include "core/modele/transaction.h"

class GestionnaireBase;

// Traduit les objets Transaction en requêtes SQL préparées, et inversement.
// Toutes les valeurs sont liées (RT-05) : seuls des morceaux fixes de SQL sont
// assemblés, jamais une valeur issue de l'utilisateur.
class DepotTransaction
{
public:
    // Le gestionnaire doit déjà être ouvert et vivre plus longtemps que le dépôt.
    // Injection par le constructeur (Dossier 02, § 1.3) : pas de singleton.
    explicit DepotTransaction(GestionnaireBase *base);

    // Transactions correspondant au filtre, triées par date décroissante puis
    // identifiant décroissant. Le texte est ignoré ici : il sera traité en M6.
    QList<Transaction> lister(const FiltreTransactions &filtre,
                              bool *lecture_reussie = nullptr) const;

    // La transaction demandée ; si elle n'existe pas, la valeur renvoyée a id == 0.
    Transaction trouver(int id) const;

    // Ajoute une transaction et renvoie son identifiant, ou 0 en cas d'échec.
    // Sprint 08 (BO-3) : les etiquettes portees par la structure sont ecrites dans la foulee,
    // une fois l'identifiant connu. Une liste vide n'ecrit rien (aucune etiquette).
    // Les valeurs ne sont pas validées ici : la base reste le dernier filet,
    // mais c'est ServiceTransaction qui produit les messages lisibles (RT-08).
    int inserer(const Transaction &transaction);

    // Modifie tous les champs éditables et met à jour modifie_le.
    // Renvoie false si l'identifiant est inconnu.
    bool mettre_a_jour(const Transaction &transaction);

    // Sprint 07 : reinsere une transaction avec SON identifiant (annulation d'une
    // suppression). La cle primaire est donc fournie par l'appelant, ce que SQLite accepte
    // sans difficulte ; la sequence de la table n'est pas reecrite, mais SQLite choisit
    // toujours max(id) + 1 pour une insertion normale, donc l'identifiant rendu ne sera
    // jamais reattribue.
    int inserer_avec_identifiant(const Transaction &transaction);

    // Supprime la transaction. Renvoie false si l'identifiant est inconnu.
    bool supprimer(int id);

    // Sprint 08 (BO-3) : les etiquettes portees par la structure font FOI. Une liste vide
    // retire donc toutes les etiquettes de l'operation -- c'est ce que veut le dialogue,
    // qui envoie toujours l'etat complet de sa selection.
    //
    // Nombre de transactions du compte / de la catégorie (0 si aucun).
    int compter_par_compte(int compte_id) const;
    int compter_par_categorie(int categorie_id) const;

    // Change la catégorie de toutes les transactions concernées.
    // Renvoie true si la requête a réussi, même quand aucune transaction n'était
    // concernée : c'est le cas normal avant la suppression d'une catégorie vide.
    // Aucune transaction SQL n'est ouverte ici (R-TX) ; le service appelant groupe
    // la réaffectation et la suppression dans une seule transaction.
    bool reaffecter_categorie(int ancienne_categorie_id, int nouvelle_categorie_id);

    // Somme des montants d'un compte pour un type ; 0 (et non NULL) si aucune ligne.
    qint64 somme(int compte_id, TypeTransaction type) const;

    // Total des dépenses des catégories données, bornes de dates incluses.
    // Une liste vide renvoie 0 sans interroger la base (attendu par M5).
    qint64 total_depenses(const QList<int> &categories_ids,
                          const QDate &debut,
                          const QDate &fin,
                          bool *lecture_reussie = nullptr) const;

    // S9a (tableau de bord) : total des depenses, TOUTES categories confondues, bornes de
    // dates incluses. Meme regle que total_depenses() : une date invalide est une borne
    // absente, et 0 est renvoye s'il n'y a rien. type = depense uniquement.
    qint64 total_depenses_periode(const QDate &debut, const QDate &fin,
                                  bool *lecture_reussie = nullptr) const;

    // S9a : les depenses par categorie sur la periode, du plus gros au plus petit. La categorie
    // 0 (aucune) est exclue : elle ne peut pas etre « la plus consommee ». Le service y joint
    // les noms ; le depot ne connait que des identifiants.
    // lecture_reussie distingue une période vide d'une erreur SQL (dont SUM hors qint64).
    QList<QPair<int, qint64> > totaux_par_categorie(const QDate &debut, const QDate &fin,
                                                  bool *lecture_reussie = nullptr) const;

    // S10 : une requête bornée, une ligne par date ayant au moins une dépense.
    // Échec distingué d'une période vide ; bornes inclusives et obligatoires.
    bool depenses_par_jour(const QDate &debut, const QDate &fin,
                           QList<DepenseJour> *resultats) const;
    // Une lecture commune au calendrier et aux analyses : groupes date/catégorie/type.
    bool activites_par_jour(const QDate &debut, const QDate &fin,
                            QList<ActiviteJour> *resultats) const;

private:
    // Sprint 08 : remplit etiquettes_ids pour toutes les transactions lues, en UNE requete.
    // Une requete par ligne ferait 500 requetes pour un tableau de 500 operations.
    void charger_etiquettes(QList<Transaction> &transactions) const;
    // Ecrit les liaisons d'une operation : retire tout, puis repose ce que la structure porte.
    bool ecrire_etiquettes(int transaction_id, const QList<int> &etiquettes);

    GestionnaireBase *m_base; // prêté, jamais possédé, jamais nullptr (voir .cpp)

    Q_DISABLE_COPY(DepotTransaction)
};

#endif // DEPOT_TRANSACTION_H
