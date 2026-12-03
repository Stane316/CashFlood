// ----------------------------------------------------------------------------
// proxy_transactions.cpp
// Role : implementation de proxy_transactions.h.
// Module : M4 (transactions), etape U2 de la fiche   Date : 03/12/2026
// ----------------------------------------------------------------------------
#include "proxy_transactions.h"

#include "modele_transactions.h"
#include "core/texte.h"

ProxyTransactions::ProxyTransactions(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    // Le tri se fait sur Qt::UserRole : la date reste une date, le montant reste un
    // nombre signe. Trier sur le texte affiche mettrait « 12 000 » avant « 900 »
    // (piege 1 de la fiche M4, mesure).
    setSortRole(Qt::UserRole);
    setFilterCaseSensitivity(Qt::CaseInsensitive);
}

void ProxyTransactions::definir_texte(const QString &texte)
{
    const QString replie = Texte::sans_casse_ni_accents(texte.trimmed());
    if (replie == m_texte_replie)
        return;

    m_texte_replie = replie;
    invalidateFilter();
}

QString ProxyTransactions::texte() const
{
    return m_texte_replie;
}

int ProxyTransactions::nombre_visible() const
{
    return rowCount();
}

bool ProxyTransactions::filterAcceptsRow(int source_row, const QModelIndex &source_parent) const
{
    if (m_texte_replie.isEmpty())
        return true;

    const QAbstractItemModel *modele = sourceModel();
    if (modele == nullptr)
        return true;

    // On cherche dans les trois colonnes qui portent du texte : description, categorie,
    // compte. Chercher dans la date ou le montant n'aurait pas de sens.
    const int colonnes[] = { ModeleTransactions::ColonneDescription,
                            ModeleTransactions::ColonneCategorie,
                            ModeleTransactions::ColonneCompte };
    for (const int colonne : colonnes) {
        const QModelIndex index = modele->index(source_row, colonne, source_parent);
        const QString texte = modele->data(index, Qt::DisplayRole).toString();
        if (Texte::sans_casse_ni_accents(texte).contains(m_texte_replie))
            return true;
    }
    return false;
}
