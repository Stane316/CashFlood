// ----------------------------------------------------------------------------
// service_categorie.h
// Rôle    : les règles des catégories (RM-K1 : nom, unicité ; RM-K2 : suppression sûre).
// Module  : M3 (catégories)   Auteur : Stane (reprise de la tâche de Kiri — D8)   Date : 01/12/2026
// Remarque: étapes S1 à S6 de la fiche M3, dont S4 (réaffectation vers « Divers » dans une
//           seule transaction SQL) et S5 (atomicité quand « Divers » manque). S7 (effets sur
//           les budgets) reste à faire : DepotBudget existe depuis M5-D, il ne manque que la
//           décision de l'ajouter au constructeur. Aucun en-tête de QtWidgets ici : le
//           service n'affiche rien.
// ----------------------------------------------------------------------------
#ifndef SERVICE_CATEGORIE_H
#define SERVICE_CATEGORIE_H

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

#include "core/modele/categorie.h"
#include "core/modele/resultat.h"

class DepotCategorie;
class DepotTransaction;
class GestionnaireBase;
class DepotRecurrence;

// Les regles metier des categories, et rien d'autre : l'interface affiche, la page decide,
// le depot ecrit. « Divers » est reconnue par est_systeme, jamais par son nom (piege 3).
class ServiceCategorie : public QObject
{
    Q_OBJECT

public:
    // RM-K1 : 1 a 40 caracteres, espaces de debut et de fin retires.
    enum { LONGUEUR_NOM_MAX = 40 };

    // Sens d'un deplacement dans la liste (etape U6 de la fiche M3).
    enum class Sens
    {
        monter,
        descendre
    };

    // DepotCategorie : la table des catégories. DepotTransaction : la réaffectation des
    // opérations (S4), sans quoi rien ne serait possible. GestionnaireBase : la transaction
    // SQL qui rend la réaffectation et la suppression atomiques (S5, R-TX).
    // Les trois sont prêtés : le service ne les possède pas et ne les détruit pas.
    ServiceCategorie(DepotCategorie *depot, DepotTransaction *depot_transactions,
                     GestionnaireBase *gestionnaire, QObject *parent = nullptr);

    QList<Categorie> lister() const;

    // S15 : les modèles suivent la même réaffectation vers « Divers » que les transactions.
    void definir_depot_recurrence(DepotRecurrence *depot) { m_depot_recurrence = depot; }

    // La categorie systeme (est_systeme = 1). Si elle manquait, la valeur rendue aurait
    // id == 0 : c'est a l'appelant de refuser, et c'est ce que font renommer et supprimer.
    Categorie divers() const;

    // RM-K1 pour le nom ; BO-3 (CO-5, CO-6) pour la couleur.
    // Une couleur VIDE n'est pas une faute : le service attribue la premiere couleur de la
    // palette qu'aucune categorie ne porte (CO-6). Une couleur MAL ECRITE est refusee et rien
    // n'est cree : on ne corrige jamais une saisie en silence.
    Resultat creer(const QString &nom, const QString &couleur = QString());

    // RM-K1, avec ignorer_id : une categorie peut changer la casse de son propre nom
    // (« Transport » -> « transport »), sinon ce serait impossible (piege 4).
    // Refus pour « Divers ». Une couleur vide conserve celle deja enregistree ; une couleur
    // mal ecrite est refusee et rien n'est modifie (BO-3, CO-5).
    Resultat renommer(int id, const QString &nom, const QString &couleur = QString());

    // RM-K2, étapes S4 et S5 : les opérations de la catégorie sont RÉAFFECTÉES à « Divers »
    // puis la catégorie est supprimée, le tout dans UNE transaction SQL. Si « Divers » manque,
    // rien n'est ouvert et rien ne change : un message, et les opérations restent où elles
    // sont. Refus pour « Divers » et pour un identifiant inconnu.
    Resultat supprimer(int id);

    // Nombre d'opérations rangées dans cette catégorie : c'est le nombre que la confirmation
    // de suppression annonce à l'utilisateur (« 3 opérations seront déplacées »).
    int nombre_transactions(int id) const;

    // Étape U6 : déplace une catégorie d'un rang vers le haut ou vers le bas. L'ordre complet
    // est réécrit d'un seul geste, dans une transaction SQL : un réordonnancement touche
    // plusieurs lignes, il ne doit pas rester à moitié fait.
    // Refus pour « Divers » (elle reste toujours la dernière) et pour un identifiant inconnu.
    // Une catégorie déjà en bout de liste ne bouge pas : c'est un succès sans effet, et
    // aucun signal — rien n'a changé.
    Resultat deplacer(int id, Sens sens);

signals:
    // Emis apres chaque modification reussie, jamais apres un echec (RT-17).
    void categories_modifiees();

private:
    // Vrai si les trois dépendances sont là. Même convention que ServiceTransaction et
    // ServiceBudget : un message, jamais un plantage.
    bool est_pret() const;

    // RM-K1 sans effet de bord : renvoie le nom nettoye (espaces retires) dans « nom_propre ».
    // « ignorer_id » vaut l'identifiant de la categorie renommee, ou 0 a la creation.
    Resultat verifier_nom(const QString &nom, int ignorer_id, QString *nom_propre) const;

    // BO-3 (CO-6) : les couleurs deja portees par les categories, pour savoir laquelle est
    // libre. Les vides sont ignorees : une categorie sans couleur n'occupe rien.
    QStringList couleurs_prises() const;

    DepotCategorie *m_depot;
    DepotTransaction *m_depot_transactions;
    GestionnaireBase *m_gestionnaire;
    DepotRecurrence *m_depot_recurrence = nullptr;
};

#endif // SERVICE_CATEGORIE_H
