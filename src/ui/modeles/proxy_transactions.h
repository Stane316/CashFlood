// ----------------------------------------------------------------------------
// proxy_transactions.h
// Role : l'intermediaire entre le modele et la vue : il TRIE sans toucher au modele
//        (règle des transactions, 2.4).
// Remarque: ce proxy portait aussi la recherche par texte, « en attendant recherche ».
// recherche est arrive et la page passe desormais par le service: le
//            texte rentre dans FiltreTransactions et c'est ServiceTransaction::rechercher
// qui l'applique, en C++. Deux recherches auraient fini par ne plus dire
//            la meme chose (defaut recherche): la recherche texte a donc ete RETIREE d'ici,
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
