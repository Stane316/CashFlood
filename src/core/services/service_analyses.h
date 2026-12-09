// ----------------------------------------------------------------------------
// service_analyses.h
// Rôle : analyses purement calculées, sans accès aux données ni interface (S10).
// Module : S10 (N-3, N-4)   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
#ifndef SERVICE_ANALYSES_H
#define SERVICE_ANALYSES_H
#include <QDate>
#include <QList>
#include "core/modele/depense_jour.h"
#include "core/modele/transaction.h"

class ServiceAnalyses
{
public:
    struct Variation {
        bool disponible = false;
        qint64 actuel = 0;
        qint64 precedent = 0;
        qint64 difference = 0;
        qint64 pourcentage = 0;
    };
    struct Jour {
        bool disponible = false;
        int jour_semaine = 0; // Qt : lundi 1, dimanche 7
        qint64 total = 0;
    };
    struct Categorie {
        bool disponible = false;
        int id = 0;
        Variation variation;
    };
    struct Projection {
        bool disponible = false;
        qint64 montant = 0;
        int jours_ecoules = 0;
        int jours_mois = 0;
    };

    // Toutes les analyses ignorent les dates futures ; il faut au moins 10 opérations
    // valides réparties sur au moins 15 dates calendaires (écart >= 14 jours).
    static bool donnees_suffisantes(const QList<Transaction> &transactions, const QDate &reference);
    // Mois courant à date vs même nombre de jours du mois précédent, plafonné à sa fin.
    // Le libellé doit préciser la fenêtre ; les durées peuvent différer en fin de mois.
    static Variation comparer_mois(const QList<Transaction> &transactions, const QDate &reference);
    static Jour jour_plus_depensier(const QList<Transaction> &transactions, const QDate &reference);
    static Categorie categorie_en_hausse(const QList<Transaction> &transactions, const QDate &reference);
    static Projection projection_mensuelle(const QList<Transaction> &transactions, const QDate &reference);
    // 0 = aucune dépense ; 1..4 = quartiles de montants strictement positifs.
    // Les ex aequo partagent le même niveau ; le seuil est le rang le plus proche.
    static int niveau(qint64 montant, const QList<DepenseJour> &jours);
};
#endif // SERVICE_ANALYSES_H
