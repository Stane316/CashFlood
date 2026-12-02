// ----------------------------------------------------------------------------
// service_categorie.h
// Rôle    : les règles des catégories (RM-K1 : nom, unicité ; RM-K2 : suppression sûre).
// Module  : M3 (catégories)   Auteur : Stane (reprise de la tâche de Kiri — D8)   Date : 01/12/2026
// Remarque: étapes S1 à S3 et S6 de la fiche M3. S4/S5 (réaffectation vers « Divers » dans une
//           transaction SQL) attendent DepotTransaction, donc M4-D ; S7 attend DepotBudget, donc
//           M5-D. Aucun en-tête de QtWidgets ici : le service n'affiche rien.
// ----------------------------------------------------------------------------
#ifndef SERVICE_CATEGORIE_H
#define SERVICE_CATEGORIE_H

#include <QList>
#include <QObject>
#include <QString>

#include "core/modele/categorie.h"
#include "core/modele/resultat.h"

class DepotCategorie;

// Les regles metier des categories, et rien d'autre : l'interface affiche, la page decide,
// le depot ecrit. « Divers » est reconnue par est_systeme, jamais par son nom (piege 3).
class ServiceCategorie : public QObject
{
    Q_OBJECT

public:
    // RM-K1 : 1 a 40 caracteres, espaces de debut et de fin retires.
    enum { LONGUEUR_NOM_MAX = 40 };

    explicit ServiceCategorie(DepotCategorie *depot, QObject *parent = nullptr);

    QList<Categorie> lister() const;

    // La categorie systeme (est_systeme = 1). Si elle manquait, la valeur rendue aurait
    // id == 0 : c'est a l'appelant de refuser, et c'est ce que font renommer et supprimer.
    Categorie divers() const;

    // RM-K1. « couleur » est reservee au bonus de personnalisation : l'interface passe un
    // texte vide, et le noyau n'en fait rien pour l'instant.
    Resultat creer(const QString &nom, const QString &couleur = QString());

    // RM-K1, avec ignorer_id : une categorie peut changer la casse de son propre nom
    // (« Transport » -> « transport »), sinon ce serait impossible (piege 4).
    // Refus pour « Divers ». Une couleur vide conserve celle deja enregistree.
    Resultat renommer(int id, const QString &nom, const QString &couleur = QString());

    // Refus pour « Divers » et pour un identifiant inconnu.
    // ETAPE S3 : la reaffectation des transactions vers « Divers » (RM-K2) n'est pas encore
    // faite ; le depot refuse la suppression d'une categorie utilisee et le service traduit ce
    // refus. L'etape S4 remplacera ce corps, sans changer la signature.
    Resultat supprimer(int id);

signals:
    // Emis apres chaque modification reussie, jamais apres un echec (RT-17).
    void categories_modifiees();

private:
    // RM-K1 sans effet de bord : renvoie le nom nettoye (espaces retires) dans « nom_propre ».
    // « ignorer_id » vaut l'identifiant de la categorie renommee, ou 0 a la creation.
    Resultat verifier_nom(const QString &nom, int ignorer_id, QString *nom_propre) const;

    DepotCategorie *m_depot;
};

#endif // SERVICE_CATEGORIE_H
