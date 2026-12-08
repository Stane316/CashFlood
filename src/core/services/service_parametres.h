// ----------------------------------------------------------------------------
// service_parametres.h
// Rôle    : les réglages de l'utilisateur et les règles qui les gouvernent (M5, étape R2).
// Module  : M5 (budgets et réglages)   Auteur : Stane   Date : 01/12/2026
// ----------------------------------------------------------------------------
#ifndef SERVICE_PARAMETRES_H
#define SERVICE_PARAMETRES_H

#include <QObject>

#include "core/modele/resultat.h"

class DepotParametre;

// Les reglages de l'utilisateur et les regles qui les gouvernent. Pour l'instant : le jour de
// debut du "mois" budgetaire (PQ-8 : un seul reglage, global). N'affiche rien (pas de QtWidgets).
class ServiceParametres : public QObject
{
    Q_OBJECT

public:
    // Premier et dernier jour permis. 28 et non 31 : tous les mois ont un 28, donc la periode
    // existe toujours (voir PeriodeBudgetaire). Une enumeration plutot que "static const int" :
    // en C++11, une constante de classe passee par reference (QCOMPARE, par exemple) exige
    // une definition supplementaire dans le .cpp, sinon l'edition de liens echoue.
    enum { JOUR_DEBUT_MIN = 1, JOUR_DEBUT_MAX = 28 };

    explicit ServiceParametres(DepotParametre *depot, QObject *parent = nullptr);

    // Jour (1 a 28) ou commence chaque periode. Vaut 1 (mois calendaire) tant que rien n'est
    // enregistre, et aussi si la valeur enregistree est inexploitable : une base abimee ne
    // doit jamais faire planter l'affichage.
    int jour_debut_mois() const;

    Resultat definir_jour_debut_mois(int jour);

    // BO-4 (10/12) : le mode d'affichage choisi, 0 = clair, 1 = sombre. Regle unique, donc
    // ici et pas dans l'interface : la fenetre ne connait que ces deux valeurs, jamais le nom
    // de la cle ni la table `parametres` (RT-13). Une valeur absente, vide ou illisible rend
    // 0 : le produit s'ouvre en clair sur une base neuve ou abimee, il ne refuse pas de
    // s'ouvrir pour une preference d'affichage.
    enum { MODE_CLAIR = 0, MODE_SOMBRE = 1 };
    int mode_affichage() const;
    Resultat definir_mode_affichage(int mode);

signals:
    // Emis apres chaque modification reussie, jamais apres un echec.
    void parametres_modifies();

private:
    DepotParametre *m_depot;
};

#endif // SERVICE_PARAMETRES_H
