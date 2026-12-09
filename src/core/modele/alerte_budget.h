// ----------------------------------------------------------------------------
// alerte_budget.h
// Rôle    : ce qu'une depense vient de faire franchir a un budget (N-6, sprint 07).
// Module  : M5 (budgets)   Exigences : EX-B3 (progression) · N-6 · PQ-3
// Auteur  : Stane            Date : 11/12/2026
// Remarque: ce n'est PAS un message pret a afficher. La structure porte des faits (nom,
//           pourcentage, depassement) ; le texte francais est construit par l'interface.
//           Le coeur ne redige pas de phrase : il n'a pas a connaitre la typographie du
//           produit, et un test de calcul n'a pas a comparer des chaînes.
// ----------------------------------------------------------------------------
#ifndef ALERTE_BUDGET_H
#define ALERTE_BUDGET_H

#include <QString>

// Ce qu'une depense vient de faire franchir. Sert a la fenetre, qui en fait une phrase ;
// ne contient aucun texte affichable, aucun seuil (il vient de ServiceBudget) et aucune
// couleur : une alerte est un FAIT, pas un message.
struct AlerteBudget
{
    // Le seuil franchi. seuil_80 se signale une seule fois par budget et par periode ;
    // depassement se signale a chaque depense qui laisse le budget au-dessus de son plafond.
    enum class Type
    {
        seuil_80,
        depassement
    };

    int budget_id = 0;
    QString nom;                 // le nom du budget, tel que l'utilisateur l'a ecrit
    Type type = Type::seuil_80;
    int pourcentage = 0;         // progression APRES la depense (peut depasser 100)
    qint64 depassement = 0;      // plafond - depense, positif seulement si depasse

    bool est_depassement() const { return type == Type::depassement; }
};

#endif // ALERTE_BUDGET_H
