// ----------------------------------------------------------------------------
// modele_categories.cpp
// Role : implementation de modele_categories.h.
// Module : M3 (categories), etage U   Auteur : Stane   Date : 03/12/2026
// ----------------------------------------------------------------------------
#include "modele_categories.h"

#include "ui/composants.h"

ModeleCategories::ModeleCategories(QObject *parent)
    : QAbstractTableModel(parent)
{
}

int ModeleCategories::rowCount(const QModelIndex &parent) const
{
    // Un tableau indexe ne se comporte pas comme un arbre : une ligne n'a pas d'enfant.
    return parent.isValid() ? 0 : m_categories.size();
}

int ModeleCategories::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : NombreColonnes;
}

QVariant ModeleCategories::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_categories.size()) {
        return QVariant();
    }

    const Categorie &categorie = m_categories.at(index.row());

    switch (role) {
    case Qt::DisplayRole:
        switch (index.column()) {
        case ColonneNom:
            return categorie.nom;
        case ColonneType:
            // Le mot est le meme partout : l'utilisateur lit « Systeme » pour la categorie
            // qui ne peut etre ni renommee ni supprimee (fiche M3, recette R1 et R4).
            return categorie.est_systeme ? tr("Système") : tr("Personnalisée");
        case ColonneOperations:
            return QString::number(m_nombres.value(categorie.id, 0));
        default:
            return QVariant();
        }

    case Qt::DecorationRole:
        // BO-3 (CO-9) : la pastille devant le NOM, et rien ailleurs. Une colonne de plus
        // aurait casse la mesure des 960x600 pour un gain nul (decision D3) : le nom porte
        // deja la couleur dans l'oeil.
        if (index.column() == ColonneNom) {
            return Composants::pastille_categorie(categorie.couleur);
        }
        return QVariant();

    case Qt::TextAlignmentRole:
        // Les nombres s'alignent a droite, comme partout dans l'application.
        return index.column() == ColonneOperations ? int(Qt::AlignRight | Qt::AlignVCenter)
                                                   : int(Qt::AlignLeft | Qt::AlignVCenter);

    case Qt::ToolTipRole:
        if (index.column() == ColonneOperations) {
            const int nombre = m_nombres.value(categorie.id, 0);
            return nombre == 0
                       ? tr("Aucune opération dans cette catégorie.")
                       : tr("%1 opération(s) seront déplacées vers « Divers » si vous "
                            "supprimez cette catégorie.")
                             .arg(nombre);
        }
        if (categorie.est_systeme) {
            return tr("Catégorie système : elle ne peut être ni renommée, ni supprimée, "
                      "ni déplacée.");
        }
        return QVariant();

    case Qt::UserRole:
        // L'identifiant, pour que l'interface n'ait jamais a le deduire du texte affiche.
        return categorie.id;

    case Qt::UserRole + 1:
        return categorie.est_systeme;

    default:
        return QVariant();
    }
}

QVariant ModeleCategories::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal) {
        return QVariant();
    }

    switch (section) {
    case ColonneNom:
        return tr("Catégorie");
    case ColonneType:
        return tr("Type");
    case ColonneOperations:
        return tr("Opérations");
    default:
        return QVariant();
    }
}

void ModeleCategories::definir(const QList<Categorie> &categories, const QHash<int, int> &nombres)
{
    beginResetModel();
    m_categories = categories;
    m_nombres = nombres;
    endResetModel();
}

Categorie ModeleCategories::categorie_a(int ligne) const
{
    if (ligne < 0 || ligne >= m_categories.size()) {
        return Categorie();
    }
    return m_categories.at(ligne);
}

int ModeleCategories::ligne_de_id(int id) const
{
    for (int ligne = 0; ligne < m_categories.size(); ++ligne) {
        if (m_categories.at(ligne).id == id) {
            return ligne;
        }
    }
    return -1;
}
