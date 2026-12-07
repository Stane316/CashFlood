// ----------------------------------------------------------------------------
// proxy_transactions.h
// Role : l'intermediaire entre le modele et la vue : il TRIE sans toucher au modele
//        (fiche M4, 2.4).
// Module : M4 (transactions) et M6 (recherche)   Auteur : Stane   Date : 03/12/2026 (lot L7)
// Remarque : ce proxy portait aussi la recherche par texte, « en attendant M6-T1 ».
//            M6-T1 est arrive (lot L6) et la page passe desormais par le service : le
//            texte rentre dans FiltreTransactions et c'est ServiceTransaction::rechercher
//            qui l'applique, en C++ (S1). Deux recherches auraient fini par ne plus dire
//            la meme chose (defaut M6-3) : la recherche texte a donc ete RETIREE d'ici,
//            et il ne reste que le tri, qui est bien sa raison d'etre.
// ----------------------------------------------------------------------------
#ifndef PROXY_TRANSACTIONS_H
#define PROXY_TRANSACTIONS_H

#include <QSortFilterProxyModel>

class ProxyTransactions : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    explicit ProxyTransactions(QObject *parent = nullptr);
};

#endif // PROXY_TRANSACTIONS_H
