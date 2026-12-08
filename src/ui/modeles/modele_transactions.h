// ----------------------------------------------------------------------------
// modele_transactions.h
// Role : fournir la liste des operations a une vue, avec ses roles (fiche M4, 2.4).
// Module : M4 (transactions), etape U2 de la fiche   Auteur : Stane   Date : 03/12/2026
// Remarque : le modele ne connait ni base ni service : il recoit des listes et des tables
//            identifiant -> nom. C'est ce qui le rend testable et ce qui evite qu'une
//            requete soit ecrite ici.
// ----------------------------------------------------------------------------
#ifndef MODELE_TRANSACTIONS_H
#define MODELE_TRANSACTIONS_H

#include <QAbstractTableModel>
#include <QHash>
#include <QList>
#include <QString>

#include "core/modele/transaction.h"

class ModeleTransactions : public QAbstractTableModel
{
    Q_OBJECT

public:
    // Les cinq colonnes de la fiche M4, 2.4 : Date, Description, Categorie, Compte,
    // Montant. (Le lot L1 affichait une sixieme colonne « Type » ; elle a disparu : le
    // signe et la couleur du montant la disent deja, et la fiche n'en veut pas.)
    enum Colonne
    {
        ColonneDate = 0,
        ColonneDescription,
        ColonneCategorie,
        ColonneCompte,
        ColonneMontant,
        NombreColonnes
    };

    explicit ModeleTransactions(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

    // Remplace la liste affichee. Encadre par beginResetModel / endResetModel
    // (fiche M4, piege 12).
    void definir_transactions(const QList<Transaction> &transactions);

    // Tables identifiant -> nom. Une transaction ne porte que des identifiants : la vue
    // n'a pas acces aux depots, et c'est heureux.
    void definir_noms_comptes(const QHash<int, QString> &noms);
    void definir_noms_categories(const QHash<int, QString> &noms);

    // BO-3 (CO-9) : identifiant de categorie -> couleur. Meme principe que les noms : le
    // modele ne lit ni la base ni le service, la page lui apporte la table. Sans table, les
    // pastilles sont CERCLÉES ET VIDES (CO-10), ce qui est la verite : on ne sait rien.
    void definir_couleurs_categories(const QHash<int, QString> &couleurs);

    // L'operation d'une ligne donnee, ou une operation d'identifiant 0 si la ligne
    // n'existe pas. C'est ce que la page utilise apres mapToSource.
    Transaction transaction_a(int ligne) const;

    const QList<Transaction> &transactions() const;

private:
    QString nom_compte(int identifiant) const;
    QString nom_categorie(int identifiant) const;
    QString couleur_categorie(int identifiant) const;

    QList<Transaction> m_transactions;
    QHash<int, QString> m_noms_comptes;
    QHash<int, QString> m_noms_categories;
    QHash<int, QString> m_couleurs_categories;
};

#endif // MODELE_TRANSACTIONS_H
