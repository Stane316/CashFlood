// ----------------------------------------------------------------------------
// service_donnees.h
// Rôle    : sauvegarder le fichier de base puis réinitialiser toutes les données (M7, S1).
// Module  : M7 (réinitialisation et sauvegarde)   Exigences : EX-D1 à EX-D3 · RM-D1 · RM-D2 · D-11
// Auteur  : Fulbert                     Date : 03/12/2026
// Remarque: aucune fenêtre ici (pas de QtWidgets) : la double confirmation est le travail de
//           DialogueReinitialisation. Règle de sécurité : si la sauvegarde demandée échoue,
//           RIEN n'est effacé.
// ----------------------------------------------------------------------------
#ifndef SERVICE_DONNEES_H
#define SERVICE_DONNEES_H

#include <QDate>
#include <QObject>
#include <QString>

#include "core/modele/resultat.h"

class DepotBudget;
class DepotCategorie;
class DepotCompte;
class DepotTransaction;
class GestionnaireBase;
class DepotObjectifEpargne;
class DepotRecurrence;

// La sauvegarde de la base et sa réinitialisation (RM-D1, RM-D2). N'affiche rien (pas de
// QtWidgets) : la confirmation de l'utilisateur est demandée par DialogueReinitialisation.
// Le service ne touche à la base que par GestionnaireBase et par les lister() des dépôts.
class ServiceDonnees : public QObject
{
    Q_OBJECT

public:
    // Ce que la réinitialisation va détruire, pour que l'utilisateur confirme en connaissance
    // de cause. Simple valeur partagée, comme les autres structures du modèle.
    // "categories" compte TOUTES les catégories actuelles : celles par défaut seront recréées,
    // les autres disparaissent.
    struct Resume
    {
        int comptes = 0;
        int transactions = 0;
        int budgets = 0;
        int categories = 0;
        int objectifs_epargne = 0;
        int recurrences = 0;
    };

    ServiceDonnees(GestionnaireBase *gestionnaire,
                   DepotCompte *depot_compte,
                   DepotTransaction *depot_transaction,
                   DepotBudget *depot_budget,
                   DepotCategorie *depot_categorie,
                   QObject *parent = nullptr);

    // Remplit le résumé en interrogeant les quatre dépôts. Un service construit avant ses
    // dépendances renvoie un résumé vide, jamais un plantage.
    Resume resume() const;

    // S13 : permet d'inclure les objectifs financiers dans le résumé de réinitialisation.
    // Facultatif pour préserver les appelants de tests et outils sans page d'épargne.
    void definir_depot_objectifs(DepotObjectifEpargne *depot);
    void definir_depot_recurrences(DepotRecurrence *depot);

    // Nom de fichier proposé dans la boîte « Enregistrer sous », ex. "cashflood_2026-11-28.db".
    // Une date invalide (QDate nulle) est remplacée par la date du jour : on ne propose jamais
    // un nom vide du type "cashflood_.db".
    QString nom_sauvegarde_propose(const QDate &date) const;

    // Copie la base vers "destination" (D-11). Le fichier final n'apparaît qu'une fois la copie
    // vérifiée : on ne laisse jamais une sauvegarde à moitié écrite sous le bon nom.
    // Refuse un chemin vide, un dossier, la base elle-même et une base :memory: (aucun fichier).
    Resultat sauvegarder(const QString &destination);

    // Vrai si "chemin" est une base SQLite lisible, de même version de schéma que la base
    // ouverte. Public pour pouvoir être testé à part.
    // Virtuelle pour une seule raison : sauvegarder() refuse de renommer la copie quand cette
    // vérification échoue, et ce refus ne peut être mis à l'épreuve qu'en le faisant répondre
    // faux (sous-classe de test). Sans cela, retirer la garde ne casse aucun test (audit M7).
    virtual bool verifier_sauvegarde(const QString &chemin) const;

    // Sauvegarde d'abord, efface ensuite. Si la sauvegarde échoue : erreur et AUCUNE donnée
    // effacée (RM-D2). Le message précise toujours que rien n'a été effacé.
    Resultat reinitialiser(const QString &destination_sauvegarde);

    // Efface sans sauvegarde : l'appelant n'y recourt que sur accord explicite de l'utilisateur.
    Resultat reinitialiser_sans_sauvegarde();

signals:
    // Émis après une réinitialisation réussie, jamais après un échec : toutes les pages
    // se rechargent (RT-14, RT-17).
    void donnees_reinitialisees();

private:
    // Copie la base ouverte vers "partiel". Copie de fichier en mode "delete" ; VACUUM INTO
    // en mode WAL, où les dernières écritures vivent dans le fichier "-wal" et seraient perdues
    // par une simple copie du fichier ".db" (mesuré au M7 : 1 compte, 0 dans la copie).
    bool copier_la_base(const QString &source, const QString &partiel);

    // Vrai si les cinq dépendances sont là. Un service construit avant ses dépôts (page
    // branchée trop tôt, test mal initialisé) doit répondre par un message, jamais planter :
    // même convention que ServiceBudget, durcie le 03/12 (M5-S2).
    bool est_pret() const;

    GestionnaireBase *m_gestionnaire;
    DepotCompte *m_depot_compte;
    DepotTransaction *m_depot_transaction;
    DepotBudget *m_depot_budget;
    DepotCategorie *m_depot_categorie;
    DepotObjectifEpargne *m_depot_objectifs = nullptr;
    DepotRecurrence *m_depot_recurrences = nullptr;

    Q_DISABLE_COPY(ServiceDonnees)
};

#endif // SERVICE_DONNEES_H
