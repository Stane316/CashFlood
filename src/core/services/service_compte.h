// ----------------------------------------------------------------------------
// service_compte.h
// Role : appliquer les regles metier des comptes (nom valide, ordre, suppression).
// Module : M2 (comptes) Exigences : EX-C1, EX-C2, EX-C3, EX-C4, RM-C1, RM-C2, RM-C3
// Auteur : Flavia Date : 01/12/2026
//          CORRIGE le 02/12/2026 (audit B3) : QVector -> QList (convention du projet,
//          decision de Stane) et include correspondant. Aucune autre ligne n'a change.
// Remarque: un service ne connait ni fenetre ni QMessageBox ; il renvoie un Resultat.
// ----------------------------------------------------------------------------
#ifndef SERVICE_COMPTE_H
#define SERVICE_COMPTE_H

#include <QList>
#include <QObject>
#include <QString>

#include "core/modele/compte.h"
#include "core/modele/resultat.h"

// L'etage D et la base sont recus par pointeur (injection, RT-13) : les en-tetes
// n'ont donc pas besoin de les inclure, et le service reste testable sans interface.
class DepotCompte;
class DepotTransaction;
class GestionnaireBase;

// Sens du deplacement d'un compte dans la liste (RM-C3).
// Utilisation : deplacer(id, haut) ou deplacer(id, bas).
enum DirectionDeplacement
{
    haut,
    bas
};

class ServiceCompte : public QObject
{
    Q_OBJECT

public:
    ServiceCompte(DepotCompte *depotCompte,
                  DepotTransaction *depotTransaction,
                  GestionnaireBase *gestionnaireBase,
                  QObject *parent = nullptr);

    // Delegue au depot : tous les comptes, tries par ordre croissant.
    QList<Compte> lister() const;

    // S2c : solde courant d'un compte (solde initial + revenus - depenses) et nombre
    // d'operations qui lui sont rattachees. Ces deux lectures etaient faites par les pages
    // a travers le depot des operations ; elles remontent ici, ou elles ont leur place :
    // le service tient deja ce depot (m_depotTransaction). L'interface ne connait plus
    // aucun depot (RT-13, COUCHE-02).
    qint64 solde(const Compte &compte) const;

    // Meme nom et meme role que ServiceCategorie::nombre_transactions() : c'est le nombre
    // que la confirmation de suppression annonce a l'utilisateur.
    int nombre_transactions(int compte_id) const;

    // Cree un compte : nom nettoye, 1 a 50 caracteres, unique, solde entier
    // (negatif autorise). Le nouveau compte va en dernier. id_cree porte son id.
    Resultat creer(const QString &nom, qint64 solde_initial);

    // Renomme et/ou change le solde initial ; l'ordre ne change jamais.
    Resultat modifier(const Compte &compte);

    // Supprime le compte dans une transaction SQL, puis recompacte l'ordre (RM-C3).
    Resultat supprimer(int id);

    // Echange le compte avec son voisin. Aux extremites : sans effet et sans erreur.
    Resultat deplacer(int id, DirectionDeplacement direction);

signals:
    // Emis apres chaque modification reussie, jamais apres un echec.
    void comptes_modifies();

private:
    // RM-C1 : nom deja nettoye, non vide, 50 caracteres au plus, unique.
    // ignorer_id = 0 pour une creation, sinon l'id du compte modifie.
    Resultat verifier_nom(const QString &nom, int ignorer_id) const;

    DepotCompte *m_depotCompte;
    DepotTransaction *m_depotTransaction; // servira a S6 (nombre_transactions, soldes)
    GestionnaireBase *m_gestionnaireBase;

    Q_DISABLE_COPY(ServiceCompte)
};

#endif // SERVICE_COMPTE_H
