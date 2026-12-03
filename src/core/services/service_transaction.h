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

#include "core/modele/filtre_transactions.h"
#include "core/modele/resultat.h"
#include "core/modele/transaction.h"

// L'etage D et la base sont recus par pointeur (injection, RT-13) : les en-tetes
// n'ont donc pas besoin de les inclure, et le service reste testable sans interface.
class DepotTransaction;
class DepotCompte;
class DepotCategorie;

class ServiceTransaction : public QObject
{
    Q_OBJECT

public:
    ServiceTransaction(DepotTransaction *depotTransaction,
                       DepotCompte *depotCompte,
                       DepotCategorie *depotCategorie,
                       QObject *parent = nullptr);

    // Delegue au depot : transactions correspondant au filtre, triees par date
    // decroissante puis identifiant decroissant. Le texte sera traite en M6.
    QList<Transaction> rechercher(const FiltreTransactions &filtre) const;

    // Valide (RM-T1 a RM-T3), enregistre, puis renvoie l'identifiant cree.
    Resultat ajouter(const Transaction &transaction);

    // Memes regles (RM-T4) ; changer de compte est permis ; l'identifiant doit exister.
    Resultat modifier(const Transaction &transaction);

    // Erreur si la transaction n'existe plus.
    Resultat supprimer(int id);

signals:
    // Emis apres chaque modification reussie, jamais apres un echec.
    void transactions_modifiees();

private:
    // Applique les controles dans l'ordre impose par la fiche M4 (2.3) et renvoie
    // le premier echec. Une seule fonction pour l'ajout et la modification.
    Resultat valider(const Transaction &transaction) const;

    DepotTransaction *m_depotTransaction;
    DepotCompte *m_depotCompte;
    DepotCategorie *m_depotCategorie;

    Q_DISABLE_COPY(ServiceTransaction)
};

#endif // SERVICE_TRANSACTION_H
