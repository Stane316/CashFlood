// ----------------------------------------------------------------------------
// service_budget.h
// Rôle    : règles des budgets (RM-B1, RM-B2) et calcul de leur progression (M5, S1-S2).
// Module  : M5 (budgets et réglages)   Exigences : EX-B2 à EX-B5 · RM-B1 · RM-B2
// Auteur  : Fulbert                     Date : 03/12/2026
// Remarque: n'affiche rien (pas de QtWidgets). Il ouvre lui-même les transactions SQL
//           (R-TX), car créer ou modifier un budget écrit deux tables : le budget et ses
//           liaisons avec les catégories.
// ----------------------------------------------------------------------------
#ifndef SERVICE_BUDGET_H
#define SERVICE_BUDGET_H

#include <QDate>
#include <QList>
#include <QObject>

#include <QSet>

#include "core/modele/alerte_budget.h"
#include "core/modele/budget.h"
#include "core/modele/progression_budget.h"
#include "core/modele/resultat.h"
#include "core/modele/transaction.h"

class DepotBudget;
class DepotCategorie;
class DepotTransaction;
class GestionnaireBase;
class ServiceParametres;

// Les règles des budgets (RM-B1, RM-B2) et le calcul de leur progression.
class ServiceBudget : public QObject
{
    Q_OBJECT

public:
    // Limites des règles, publiques pour que l'interface et les tests parlent des mêmes
    // nombres.
    enum { NOM_LONGUEUR_MAX = 50 };
    static qint64 plafond_max() { return 1000000000000; } // même borne que les montants (RM-T1)

    // S9a : le categorie est necessaire pour NOMMER la categorie la plus consommee du tableau
    // de bord ; les identifiants seuls ne se lisent pas. Facultatif (nullptr) pour que les
    // appelants qui n'affichent pas le tableau de bord continuent de compiler tels quels : dans
    // ce cas, categorie_la_plus_consommee() renvoie un nom vide plutot que de planter.
    ServiceBudget(DepotBudget *depot_budget, DepotTransaction *depot_transaction,
                  ServiceParametres *parametres, GestionnaireBase *gestionnaire,
                  DepotCategorie *depot_categorie = nullptr, QObject *parent = nullptr);

    QList<Budget> lister(bool *lecture_reussie = nullptr) const;

    // Crée un budget ; en cas de succès, id_cree() du Résultat donne son identifiant.
    Resultat creer(const QString &nom, qint64 plafond, const QList<int> &categories_ids);

    // Modifie nom, plafond et catégories du budget « budget.id ».
    Resultat modifier(const Budget &budget);

    Resultat supprimer(int id);

    // La période qui contient « date_reference » avec le jour de début choisi par
    // l'utilisateur. Une seule fonction pour la page (qui affiche les dates) et pour
    // progressions() (qui les utilise) : les deux ne peuvent donc jamais se contredire.
    PeriodeBudgetaire periode_courante(const QDate &date_reference) const;

    // Le suivi de chaque budget sur la période qui contient « date_reference ». Rien n'est
    // stocké : tout est recalculé depuis les transactions, donc toujours exact (RM-B2).
    // Coût assumé : un lister() puis un total_depenses() par budget, donc N + 1 requêtes
    // pour N budgets. C'est le prix de « rien n'est stocké », et un utilisateur a quelques
    // budgets, pas des milliers. Si cela pesait un jour, la requête groupée appartiendrait
    // à DepotTransaction, pas à ce service.
    QList<ProgressionBudget> progressions(const QDate &date_reference,
                                           bool *lecture_reussie = nullptr) const;

    // ------------------------------------------------------------------------
    // Sprint 07 (N-6) — les alertes de budget au moment de la depense
    // ------------------------------------------------------------------------
    // « Quels budgets cette depense vient-elle de faire franchir ? » La transaction est
    // DEJA enregistree quand on pose la question : progressions() la compte donc deja, et
    // l'etat d'avant se retrouve en retranchant le montant. Rien n'est stocke en base.
    //
    // Trois refus, qui sont les cas limites de la fiche :
    //   - un revenu ne franchit rien : seules les depenses sont regardees ;
    //   - un budget sans plafond (0) n'a pas d'echelle : il ne peut pas etre franchi ;
    //   - une operation datee hors de la periode de reference (celle du jour) ne touche pas
    //     les budgets du mois : elle ne declenche rien.
    //
    // Le seuil 80 n'est PAS redefini ici : il est demande a la meme constante que le tableau
    // de bord (voir SEUIL_ALERTE ci-dessous, seule verite du produit).
    //
    // La fonction n'est pas const : elle retient les alertes de 80 % deja emises pour la
    // periode (une seule par budget et par periode). Ce souvenir vit en memoire, pas en
    // base : au redemarrage, on ne re-signale pas ce qui etait deja su.
    QList<AlerteBudget> alertes_de_depense(TypeTransaction type, int categorie_id,
                                           qint64 montant, const QDate &date_operation,
                                           const QDate &date_reference = QDate());

    // Le seuil d'alerte, en pourcentage du plafond. Le tableau de bord, la page Budgets et
    // les notifications lisent TOUS cette valeur : trois copies d'un meme 80 finiraient par
    // diverger.
    static int seuil_alerte() { return 80; }

    // Oublie les alertes deja emises (reinitialisation des donnees, et tests).
    void oublier_alertes() { m_alertes_80.clear(); }

    // ------------------------------------------------------------------------
    // S9a — les trois chiffres du tableau de bord (BO-8)
    // ------------------------------------------------------------------------
    // Ils vivent ICI et pas dans la page : une somme ecrite dans une page d'interface ne se
    // teste pas (aucun test n'ouvre de fenetre), et l'interface ne doit contenir aucun SQL.
    // Tous passent par la periode courante, la meme que progressions() : le tableau de bord et
    // la page Budgets ne peuvent donc jamais annoncer deux mois differents.

    // Total des depenses de la periode (toutes categories), en centimes (qint64, EX-Q4).
    // Une date invalide renvoie 0 : on n'additionne jamais « toute l'histoire du compte ».
    qint64 total_depenses(const QDate &date_reference) const;

    // Somme des restes de TOUS les budgets de la periode. Un budget depasse compte pour un
    // reste NEGATIF : la somme dit donc la verite d'ensemble, sans masquer un depassement par
    // un autre budget encore disponible.
    qint64 reste_a_depenser(const QDate &date_reference,
                            bool *lecture_reussie = nullptr) const;

    // La categorie la plus consommee de la periode. id = 0 et nom vide quand il n'y a aucune
    // depense rattachee a une categorie : l'appelant affiche alors « Aucune depense ».
    struct CategorieConsommee
    {
        int id = 0;
        QString nom;
        qint64 montant = 0;
    };
    CategorieConsommee categorie_la_plus_consommee(const QDate &date_reference) const;

    // ------------------------------------------------------------------------
    // S11b — les donnees des deux graphiques du tableau de bord (BO-1)
    // ------------------------------------------------------------------------
    // Elles vivent ici pour la meme raison que les trois chiffres de S9a : une somme
    // ecrite dans une page d'interface ne se teste pas, et une page ne contient pas de
    // SQL. AUCUNE requete nouvelle n'est ecrite : les deux methodes passent par les
    // lectures qui existent deja dans DepotTransaction.

    // Les depenses de la periode, par categorie, de la plus grosse a la plus petite.
    // La categorie 0 (« aucune ») est exclue, comme dans categorie_la_plus_consommee :
    // elle ne peut pas etre dessinee comme une part d'un camembert.
    struct DepenseCategorie
    {
        int id = 0;
        QString nom;
        QString couleur;   // celle de la categorie (BO-3) ; vide si elle n'en a pas
        qint64 montant = 0;
    };
    // Le statut facultatif permet de distinguer une période vide d'une erreur de lecture.
    QList<DepenseCategorie> depenses_par_categorie(const QDate &date_reference,
                                                   bool *lecture_reussie = nullptr) const;

    // Les revenus et les depenses des `nombre_mois` derniers mois, du plus ancien au plus
    // recent — l'ordre dans lequel un graphique en barres se lit. Une seule lecture pour
    // tout l'intervalle : on ne fait pas une requete par mois.
    struct TotauxMois
    {
        QDate debut;        // premier jour du mois
        int annee = 0;
        int mois = 0;
        qint64 revenus = 0;
        qint64 depenses = 0;
        // Une valeur invalide ne doit jamais être présentée comme un total exact.
        bool revenus_debordement = false;
        bool depenses_debordement = false;
    };
    QList<TotauxMois> totaux_par_mois(const QDate &date_reference, int nombre_mois = 6) const;

    // ------------------------------------------------------------------------
    // S06 (10/12/2026) — les totaux de la PERIODE BUDGETAIRE, pour les cartes KPI
    // ------------------------------------------------------------------------
    // Pourquoi pas totaux_par_mois() : les deux ne parlent pas du meme intervalle. Depuis
    // que le jour de debut est reglable, « ce mois » pour l'utilisateur qui a choisi le 25
    // va du 25 au 24, alors que totaux_par_mois() decoupe en mois CALENDAIRES. Un tableau
    // de bord dont les revenus et les budgets ne tomberaient pas sur le meme intervalle
    // annoncerait deux verites a la fois : ces totaux passent donc par periode_courante(),
    // exactement comme total_depenses() et progressions().
    // Aucune requete SQL nouvelle : une seule lecture par lister() du depot, celle qui
    // existe deja, et le tri se fait en memoire.
    struct TotauxPeriode
    {
        QDate debut;
        QDate fin;
        qint64 revenus = 0;
        qint64 depenses = 0;
        int nombre_operations = 0;

        bool est_vide() const { return nombre_operations == 0; }
        // Flux net et non « solde » : ce n'est pas un solde bancaire (D-SOLDE, sprint 03).
        qint64 flux_net() const { return revenus - depenses; }
    };
    TotauxPeriode totaux_periode(const QDate &date_reference,
                                 bool *lecture_reussie = nullptr) const;

    // La meme chose sur la periode PRECEDENTE, pour la variation « par rapport au mois
    // dernier ». L'appelant decide de ne rien afficher quand elle est vide : un pourcentage
    // calcule sur zero n'existe pas (voir la page du tableau de bord).
    TotauxPeriode totaux_periode_precedente(const QDate &date_reference,
                                             bool *lecture_reussie = nullptr) const;

signals:
    // Émis après chaque création, modification ou suppression réussie, jamais après un
    // échec.
    void budgets_modifies();

private:
    // Vrai si les quatre dépendances sont là. Un service construit avant ses dépôts (page
    // branchée trop tôt, test mal initialisé) doit répondre par un message, jamais planter :
    // même convention que ServiceTransaction, durcie le 03/12 (M4-S2).
    bool est_pret() const;

    // Applique RM-B1 à la saisie. En cas de succès, « nom » et « categories_ids » sont
    // remplacés par leur version nettoyée (espaces retirés, doublons retirés).
    Resultat valider(QString *nom, qint64 plafond, QList<int> *categories_ids) const;

    // Le verdict pour UN budget : depassement, franchissement du seuil, ou rien. Sorti de
    // alertes_de_depense() pour que la boucle reste courte, et pour que la regle « une fois
    // par periode » se lise a un seul endroit.
    bool verdict_pour_budget(const ProgressionBudget &suivi, int pourcentage_avant,
                             const QString &cle, AlerteBudget *alerte);

    // Vrai si l'operation datee tombe dans la MEME periode budgetaire que la reference.
    bool concerne_la_periode_courante(const QDate &date_operation,
                                      const QDate &date_reference) const;

    // Enregistre via une fonction du dépôt, entourée d'une transaction (tout ou rien).
    Resultat enregistrer_en_transaction(const Budget &budget, bool est_creation);
    // S06 : le corps commun des deux totaux de periode. Prend la periode en parametre pour
    // que la periode courante et la precedente ne puissent pas diverger dans leur calcul.
    TotauxPeriode totaux_de(const PeriodeBudgetaire &periode,
                             bool *lecture_reussie = nullptr) const;

    DepotBudget *m_depot_budget;
    DepotTransaction *m_depot_transaction;
    DepotCategorie *m_depot_categorie;
    ServiceParametres *m_parametres;
    // Les alertes de 80 % deja emises : « identifiant du budget / debut de periode ».
    QSet<QString> m_alertes_80;
    GestionnaireBase *m_gestionnaire;

    Q_DISABLE_COPY(ServiceBudget)
};

#endif // SERVICE_BUDGET_H
