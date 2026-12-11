// ----------------------------------------------------------------------------
// proxy_transactions.cpp
// Role : implementation de proxy_transactions.h.
// ----------------------------------------------------------------------------
#include "proxy_transactions.h"

ProxyTransactions::ProxyTransactions(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    // Le tri se fait sur Qt::UserRole : la date reste une date, le montant reste un
    // nombre signe. Trier sur le texte affiche mettrait « 12 000 » avant « 900 »
    // (piege 1 de la règle des transactions, mesure).
    setSortRole(Qt::UserRole);
}
