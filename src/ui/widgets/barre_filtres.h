// ----------------------------------------------------------------------------
// barre_filtres.h
// Role : la barre de filtres de la fiche M6, branchee sur la page Transactions.
// Module : M4 (transactions) pour l'usage, M6 pour la maquette   Date : 03/12/2026
// Remarque : la maquette (barre_filtres.ui) existait depuis le lot M6-U1 sans code.
//            Elle en a un maintenant : elle construit un FiltreTransactions, et elle ne
//            sait rien de la base ni de la page.
// ----------------------------------------------------------------------------
#ifndef BARRE_FILTRES_H
#define BARRE_FILTRES_H

#include <QWidget>

#include "core/modele/filtre_transactions.h"

class DepotCategorie;
class DepotCompte;
class QLabel;

namespace Ui { class BarreFiltres; }

class BarreFiltres : public QWidget
{
    Q_OBJECT

public:
    // Les depots servent a remplir les listes deroulantes. Aucune requete n'est ecrite
    // ici : on demande lister() et on affiche.
    BarreFiltres(DepotCompte *comptes, DepotCategorie *categories, QWidget *parent = nullptr);
    ~BarreFiltres() override;

    // Le filtre courant, construit a partir de l'etat des champs. Un champ vide ou une
    // case decochee donne la valeur NEUTRE du filtre (0, date invalide, TypeFiltre::tous).
    FiltreTransactions filtre() const;

    // Le texte de recherche, tenu a part : il ne descend pas jusqu'au SQL tant que M6-T1
    // n'est pas fait. La page le passe au proxy.
    QString texte() const;

    // Remet tous les champs a zero sans emettre de signal (la page decide quand recharger).
    void reinitialiser();

    // « 12 opérations affichées sur 6 » : la page fournit les deux nombres.
    void afficher_resume(int visibles, int total);

signals:
    // Emis des qu'un critere change. La page recharge alors tout.
    void filtre_modifie();

private slots:
    void sur_texte_modifie();
    void sur_critere_modifie();
    void sur_reinitialiser();
    void sur_ce_mois();
    void sur_mois_dernier();

private:
    void remplir_listes();
    void activer_dates();
    // Lit un champ de montant. Un texte illisible ne filtre pas et se signale.
    bool lire_borne(const QString &texte, qint64 *valeur, bool est_minimum) const;

    Ui::BarreFiltres *m_ui;
    DepotCompte *m_comptes;
    DepotCategorie *m_categories;
};

#endif // BARRE_FILTRES_H
