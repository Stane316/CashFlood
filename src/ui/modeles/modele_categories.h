// ----------------------------------------------------------------------------
// modele_categories.h
// Role : la liste des categories vue par un tableau (lot L5, etapes U3 a U6 de la fiche M3).
// Module : M3 (categories), etage U   Auteur : Stane   Date : 03/12/2026
// Remarque : le modele ne connait ni base ni service : il recoit une liste de Categorie et
//            une table identifiant -> nombre d'operations. C'est ce qui le rend testable
//            sans base, et ce qui interdit qu'une requete soit ecrite ici.
// ----------------------------------------------------------------------------
#ifndef MODELE_CATEGORIES_H
#define MODELE_CATEGORIES_H

#include <QAbstractTableModel>
#include <QHash>
#include <QList>

#include "core/modele/categorie.h"

class ModeleCategories : public QAbstractTableModel
{
    Q_OBJECT

public:
    // Trois colonnes : ce que l'utilisateur a besoin de lire pour decider.
    // « Operations » n'est pas un ornement : c'est le nombre que la suppression annonce
    // (« 3 operations seront deplacees »), donc il doit etre visible AVANT de cliquer.
    enum Colonne
    {
        ColonneNom = 0,
        ColonneType,
        ColonneOperations,
        NombreColonnes
    };

    explicit ModeleCategories(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

    // Remplace la liste affichee. Encadre par beginResetModel / endResetModel.
    // « nombres » : identifiant de categorie -> nombre d'operations.
    void definir(const QList<Categorie> &categories, const QHash<int, int> &nombres);

    // La categorie d'une ligne, ou une categorie d'identifiant 0 si la ligne n'existe pas.
    Categorie categorie_a(int ligne) const;

    // La ligne d'une categorie, ou -1. Sert a remettre la selection apres un rechargement
    // (renommer ne doit pas faire sauter la selection ailleurs).
    int ligne_de_id(int id) const;

private:
    QList<Categorie> m_categories;
    QHash<int, int> m_nombres;
};

#endif // MODELE_CATEGORIES_H
