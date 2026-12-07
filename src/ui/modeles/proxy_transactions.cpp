// ----------------------------------------------------------------------------
// proxy_transactions.cpp
// Role : implementation de proxy_transactions.h.
// Module : M4 (transactions) et M6 (recherche)   Auteur : Stane   Date : 03/12/2026 (lot L7)
// ----------------------------------------------------------------------------
#include "proxy_transactions.h"

ProxyTransactions::ProxyTransactions(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    // Le tri se fait sur Qt::UserRole : la date reste une date, le montant reste un
    // nombre signe. Trier sur le texte affiche mettrait « 12 000 » avant « 900 »
    // (piege 1 de la fiche M4, mesure).
    setSortRole(Qt::UserRole);
}
