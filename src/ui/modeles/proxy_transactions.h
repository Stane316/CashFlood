// ----------------------------------------------------------------------------
// proxy_transactions.h
// Role : l'intermediaire entre le modele et la vue (fiche M4, 2.4) : il trie et il
//        filtre par texte, SANS toucher au modele.
// Module : M4 (transactions), etape U2 de la fiche   Date : 03/12/2026
// Remarque : les criteres STRUCTURES (compte, categorie, type, dates, montants) ne
//            passent pas par ici : ils descendent jusqu'au SQL par le service
//            (FiltreTransactions). Ce proxy ne porte que la recherche par texte, qui
//            n'est pas encore dans le depot (elle arrive avec M6-T1). Quand elle y sera,
//            cette classe perdra sa raison d'etre et disparaitra.
// ----------------------------------------------------------------------------
#ifndef PROXY_TRANSACTIONS_H
#define PROXY_TRANSACTIONS_H

#include <QSortFilterProxyModel>
#include <QString>

class ProxyTransactions : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    explicit ProxyTransactions(QObject *parent = nullptr);

    // Texte cherche, compare sans casse et sans accents (regle unique du projet,
    // core/texte.h). Une chaine vide ne filtre rien.
    void definir_texte(const QString &texte);
    QString texte() const;

    // Nombre de lignes qui passent le filtre : ce que la page affiche vraiment.
    int nombre_visible() const;

protected:
    bool filterAcceptsRow(int source_row, const QModelIndex &source_parent) const override;

private:
    QString m_texte_replie;
};

#endif // PROXY_TRANSACTIONS_H
