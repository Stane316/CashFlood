// ----------------------------------------------------------------------------
// service_transaction.h
// Role : appliquer les regles metier des transactions (RM-T1 a RM-T4), puis
//        deleguer le stockage au depot.
// Module : M4 (transactions) Exigences : EX-T1 a EX-T5, EX-R2
// Auteur : Flavia Date : 02/12/2026
// Remarque: un service ne connait ni fenetre ni QMessageBox ; il renvoie un Resultat.
// ----------------------------------------------------------------------------
#ifndef SERVICE_TRANSACTION_H
#define SERVICE_TRANSACTION_H

#include <QList>
#include <QObject>

#include "core/modele/depense_jour.h"
#include "core/modele/activite_jour.h"
#include "core/modele/filtre_transactions.h"
#include "core/modele/resultat.h"
#include "core/modele/transaction.h"

// L'etage D et la base sont recus par pointeur (injection, RT-13) : les en-tetes
// n'ont donc pas besoin de les inclure, et le service reste testable sans interface.
class DepotTransaction;
class DepotCompte;
class DepotCategorie;
class GestionnaireBase;

class ServiceTransaction : public QObject
{
    Q_OBJECT

public:
    ServiceTransaction(DepotTransaction *depotTransaction,
                       DepotCompte *depotCompte,
                       DepotCategorie *depotCategorie,
                       QObject *parent = nullptr,
                       GestionnaireBase *gestionnaire = nullptr);

    // S10 : expose l'agrégat journalier sans faire remonter le dépôt à l'interface.
    bool depenses_par_jour(const QDate &debut, const QDate &fin,
                           QList<DepenseJour> *resultats) const;
    bool activites_par_jour(const QDate &debut, const QDate &fin,
                            QList<ActiviteJour> *resultats) const;

    // M6 (S1) : DEUX etapes. 1) le depot applique les criteres STRUCTURES (compte, categorie,
    // type, dates, montants) et ignore le texte (E6). 2) le texte est traite ICI, en C++,
    // parce que SQLite ne sait comparer sans casse que l'ASCII : « cafe » n'y trouverait
    // jamais « Café ». Une transaction reste si sa description, le nom de sa categorie ou le
    // nom de son compte contient TOUS les mots cherches, dans n'importe quel ordre.
    // Sans texte, le resultat est celui du depot, dans son ordre (date decroissante).
    QList<Transaction> rechercher(const FiltreTransactions &filtre) const;

    // M6 (S1) : verifie la COHERENCE d'un filtre avant de l'appliquer (RM-R1). L'interface
    // appelait deja ce controle sans qu'il existe ; il vaut mieux qu'il soit ici, teste, que
    // recopie dans une barre de filtres. 0 veut dire « pas de borne » : un montant maximum
    // seul n'est donc jamais compare a 0.
    Resultat valider_filtre(const FiltreTransactions &filtre) const;

    // Valide (RM-T1 a RM-T3), enregistre, puis renvoie l'identifiant cree.
    Resultat ajouter(const Transaction &transaction);

    // S14 : ajoute un ensemble déjà prévisualisé dans une transaction SQL unique.
    // Aucun signal n'est émis par ligne ; transactions_modifiees() part après commit seulement.
    // Le service doit avoir reçu le GestionnaireBase dans son constructeur.
    Resultat ajouter_lot(const QList<Transaction> &transactions);
    Resultat commencer_import_lot(const QList<Transaction> &transactions);
    Resultat continuer_import_lot(int maximum_par_etape, bool *termine);
    Resultat annuler_import_lot();
    bool import_lot_actif() const { return m_import_lot_actif; }

    // Même validation métier que l'ajout, exposée pour l'aperçu sans écriture.
    Resultat valider_pour_import(const Transaction &transaction) const { return valider(transaction); }
    // S15 : valide une occurrence avec les mêmes règles que toute transaction ordinaire.
    Resultat valider_pour_generation(const Transaction &transaction) const { return valider(transaction); }
    // À appeler uniquement après le commit atomique du lot de récurrences.
    void notifier_transactions_generees() { emit transactions_modifiees(); }

    // Après un remplacement/restauration de base, l'annulation en mémoire ne doit pas pouvoir
    // réinsérer une transaction issue de l'ancienne base.
    void oublier_transaction_annulable() { m_a_copie = false; m_copie = Transaction(); }

    // Memes regles (RM-T4) ; changer de compte est permis ; l'identifiant doit exister.
    Resultat modifier(const Transaction &transaction);

    // Erreur si la transaction n'existe plus. Suppression DEFINITIVE : c'est le geste des
    // appelants qui n'ont pas de retour visuel (aucun test existant n'a ete modifie).
    Resultat supprimer(int id);

    // ------------------------------------------------------------------------
    // Sprint 07 (N-6) : la suppression devient annulable
    // ------------------------------------------------------------------------
    // La transaction est bien SUPPRIMEE de la base immediatement : il n'existe donc jamais
    // de ligne fantome, meme si l'application est tuee pendant les six secondes. Ce qui est
    // garde, c'est une COPIE de la ligne, en memoire, le temps que le toast propose
    // « Annuler ». Au-dela, il n'y a plus rien a restaurer : la suppression est definitive.
    // (La fiche prevoyait de laisser la ligne en base jusqu'a expiration puis de la nettoyer
    // au demarrage ; garder la copie supprime le nettoyage ET le risque de fantome.)
    Resultat supprimer_reversiblement(int id);

    bool peut_restaurer() const { return m_a_copie; }
    Transaction transaction_a_restaurer() const { return m_copie; }

    // Reinseere la transaction supprimee avec le MEME identifiant et les MEMES champs.
    // Refusee si la transaction est deja revenue (restauration jouee deux fois).
    Resultat restaurer();

    // Oublie la copie : la suppression redevient definitive (fin du delai du toast).
    void oublier_la_copie();

signals:
    // Emis apres chaque modification reussie, jamais apres un echec.
    void transactions_modifiees();

    // Sprint 07 : emis par ajouter() SEULEMENT, apres succes. La fenetre s'en sert pour
    // demander les alertes de budget. Il n'est pas emis par restaurer() : annuler une
    // suppression n'est pas une nouvelle depense, et ne doit rien re-signaler.
    void transaction_ajoutee(const Transaction &transaction);

private:
    // Applique les controles dans l'ordre impose par la fiche M4 (2.3) et renvoie
    // le premier echec. Une seule fonction pour l'ajout et la modification.
    Resultat valider(const Transaction &transaction) const;

    // La copie de la derniere transaction supprimee, pour « Annuler ». Une seule : on
    // n'annule jamais deux suppressions a la fois, le toast precedent a expire.
    Transaction m_copie;
    bool m_a_copie = false;

    DepotTransaction *m_depotTransaction;
    DepotCompte *m_depotCompte;
    DepotCategorie *m_depotCategorie;
    GestionnaireBase *m_gestionnaire; // prêté ; null pour les anciens usages sans import de lot
    QList<Transaction> m_import_lot;
    int m_import_lot_index = 0;
    bool m_import_lot_actif = false;

    Q_DISABLE_COPY(ServiceTransaction)
};

#endif // SERVICE_TRANSACTION_H
