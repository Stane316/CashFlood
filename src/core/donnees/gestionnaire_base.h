// ----------------------------------------------------------------------------
// gestionnaire_base.h
// Rôle    : la connexion SQLite unique de l'application : ouverture, schema, migrations.
// Module  : M1 (base), RT-13
// Auteur  : Stane            Date : 26/11/2026
// ----------------------------------------------------------------------------
#ifndef GESTIONNAIRE_BASE_H
#define GESTIONNAIRE_BASE_H

#include <QCoreApplication>
#include <QSqlDatabase>
#include <QString>
#include "core/modele/resultat.h"

// Ouvre la base SQLite, la prepare (cles etrangeres, schema, categories par defaut) et offre
// les operations de groupe (transaction SQL). Aucune regle metier ici : elles sont dans les
// services.
class GestionnaireBase
{
    // Donne tr() a une classe qui n'herite pas de QObject.
    Q_DECLARE_TR_FUNCTIONS(GestionnaireBase)

public:
    GestionnaireBase();
    ~GestionnaireBase();

    // Ouvre (ou cree) la base. ":memory:" donne une base temporaire, pour les tests.
    Resultat ouvrir(const QString &chemin);

    // Ferme la base et retire sa connexion. Toute requete (QSqlQuery) doit etre detruite avant.
    void fermer();

    // Donne l'objet de base aux depots. Les appelants ne doivent pas en garder de copie.
    QSqlDatabase base() const;

    // Transaction SQL : "tout ou rien". Pas d’imbrication ordinaire ; le lot explicite
    // ci-dessous permet aux services participants un seul point de sauvegarde interne.
    bool commencer();
    bool valider();
    bool annuler();

    // S09 : lot explicite, reserve aux operations composites. Les transactions ordinaires
    // restent non imbriquees ; dans ce lot, les services utilisent un point de sauvegarde.
    bool commencer_lot();
    bool valider_lot();
    bool annuler_lot();


    // Numero de version du schema (PRAGMA user_version) : 0 = base neuve, -1 = lecture
    // impossible. Version actuelle : 6 (v5 objectifs/versements, v6 récurrences).
    int version_schema() const;

    // Efface toutes les donnees financieres et remet les categories par defaut (RM-D1).
    // Les parametres sont conserves : ce sont des preferences, pas des donnees financieres.
    Resultat vider_donnees(bool reactiver_accueil = false);

private:
    // Prepare une base fraichement ouverte : cles etrangeres puis schema si la base est
    // neuve. Toutes les requetes internes sont detruites avant le retour, de sorte que
    // l'appelant peut fermer() sans risque de "connection still in use".
    Resultat preparer_base();
    Resultat creer_schema();
    // Met a niveau une base v1 vers v2 : la table transactions est reconstruite pour
    // gagner sa contrainte CHECK sur date_operation. Refusee si une date est inexploitable.
    Resultat migrer_v1_vers_v2();
    // Met a niveau une base v2 vers v3 : la table categories gagne sa colonne « ordre ».
    // Les rangs sont remplis avec les identifiants, ce qui CONSERVE l'ordre affiche jusque-la
    // (le depot triait par identifiant) ; « Divers » prend le rang reserve.
    Resultat migrer_v2_vers_v3();
    // Sprint 08 (schema v4) : deux tables neuves, « etiquettes » et « transaction_etiquettes ».
    // Aucune table existante n'est touchee : migration additive.
    Resultat migrer_v3_vers_v4();
    // S13 (schema v5) : tables neuves d'objectifs et de versements; v4 reste intacte.
    Resultat migrer_v4_vers_v5();
    // S15 (schema v6) : modèles de récurrence et métadonnées nullables des transactions.
    Resultat migrer_v5_vers_v6();
    Resultat inserer_categories_par_defaut();

    QString m_nom_connexion;
    QSqlDatabase m_base;
    bool m_lot_actif = false;
    bool m_transaction_interne = false;

    Q_DISABLE_COPY(GestionnaireBase)
};

#endif // GESTIONNAIRE_BASE_H
