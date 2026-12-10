// ----------------------------------------------------------------------------
// service_budget.cpp
// Rôle    : appliquer les règles des budgets, puis déléguer le stockage au dépôt.
// Module  : M5 (budgets et réglages)   Exigences : EX-B2 à EX-B5 · RM-B1 · RM-B2
// Auteur  : Fulbert                     Date : 03/12/2026
// Remarque: le service est le contrôleur du MVC : il reçoit la saisie de la vue, la
//           contrôle, ouvre la transaction SQL et renvoie un Résultat affichable.
// ----------------------------------------------------------------------------
#include "service_budget.h"

#include <limits>

#include <QHash>
#include <QSet>

#include "core/modele/filtre_transactions.h"
#include "core/modele/transaction.h"

#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/services/service_parametres.h"

ServiceBudget::ServiceBudget(DepotBudget *depot_budget,
                             DepotTransaction *depot_transaction,
                             ServiceParametres *parametres,
                             GestionnaireBase *gestionnaire,
                             DepotCategorie *depot_categorie,
                             QObject *parent)
    : QObject(parent)
    , m_depot_budget(depot_budget)
    , m_depot_transaction(depot_transaction)
    , m_depot_categorie(depot_categorie)
    , m_parametres(parametres)
    , m_gestionnaire(gestionnaire)
{
}

bool ServiceBudget::est_pret() const
{
    return m_depot_budget != nullptr && m_depot_transaction != nullptr
           && m_parametres != nullptr && m_gestionnaire != nullptr;
}

QList<Budget> ServiceBudget::lister(bool *lecture_reussie) const
{
    if (lecture_reussie) *lecture_reussie = false;
    if (!est_pret()) return QList<Budget>();
    return m_depot_budget->lister(lecture_reussie);
}

Resultat ServiceBudget::creer(const QString &nom, qint64 plafond,
                              const QList<int> &categories_ids)
{
    if (!est_pret()) {
        return Resultat::erreur(tr("Le service des budgets n'est pas initialisé."));
    }

    Budget budget;
    budget.nom = nom;
    budget.plafond = plafond;
    budget.categories_ids = categories_ids;

    const Resultat validation = valider(&budget.nom, budget.plafond, &budget.categories_ids);
    if (!validation.est_succes()) {
        return validation;
    }

    return enregistrer_en_transaction(budget, true);
}

Resultat ServiceBudget::modifier(const Budget &budget)
{
    if (!est_pret()) {
        return Resultat::erreur(tr("Le service des budgets n'est pas initialisé."));
    }

    Budget propre = budget;
    const Resultat validation = valider(&propre.nom, propre.plafond, &propre.categories_ids);
    if (!validation.est_succes()) {
        return validation;
    }

    // Vérifier l'existence ICI donne un message clair (« n'existe plus »), au lieu d'un
    // échec générique venu de la base.
    if (propre.id <= 0 || m_depot_budget->trouver(propre.id).id == 0) {
        return Resultat::erreur(tr("Ce budget n'existe plus."));
    }

    return enregistrer_en_transaction(propre, false);
}

Resultat ServiceBudget::supprimer(int id)
{
    if (!est_pret()) {
        return Resultat::erreur(tr("Le service des budgets n'est pas initialisé."));
    }

    // Une seule instruction SQL (les liaisons partent par cascade) : pas de transaction à
    // ouvrir. Un identifiant invalide ne doit jamais atteindre la base.
    if (id <= 0 || !m_depot_budget->supprimer(id)) {
        return Resultat::erreur(tr("Ce budget n'existe plus."));
    }

    emit budgets_modifies();
    return Resultat::ok();
}

PeriodeBudgetaire ServiceBudget::periode_courante(const QDate &date_reference) const
{
    // Sans le réglage du jour de début, il n'y a pas de période à calculer : on renvoie la
    // période invalide, que les appelants savent déjà traiter.
    if (!est_pret()) {
        return PeriodeBudgetaire();
    }

    return PeriodeBudgetaire::contenant(date_reference, m_parametres->jour_debut_mois());
}

QList<ProgressionBudget> ServiceBudget::progressions(const QDate &date_reference,
                                                       bool *lecture_reussie) const
{
    if (lecture_reussie) *lecture_reussie = false;
    if (!est_pret() || !date_reference.isValid()) return QList<ProgressionBudget>();

    // La période est la MÊME pour tous les budgets (le jour de début est un réglage global,
    // PQ-8) : on la calcule une fois.
    const PeriodeBudgetaire periode = periode_courante(date_reference);
    if (!periode.est_valide()) {
        return QList<ProgressionBudget>();
    }

    bool lecture_budgets = false;
    const QList<Budget> budgets = m_depot_budget->lister(&lecture_budgets);
    if (!lecture_budgets) return QList<ProgressionBudget>();
    QList<ProgressionBudget> resultats;
    for (const Budget &budget : budgets) {
        ProgressionBudget progression;
        progression.budget = budget;
        progression.periode = periode;
        bool lecture_depense = false;
        progression.depense = m_depot_transaction->total_depenses(
            budget.categories_ids, periode.debut(), periode.fin(), &lecture_depense);
        if (!lecture_depense) return QList<ProgressionBudget>();
        resultats.append(progression);
    }
    if (lecture_reussie) *lecture_reussie = true;
    return resultats;
}

// ----------------------------------------------------------------------------
// S9a — les trois chiffres du tableau de bord
// ----------------------------------------------------------------------------
qint64 ServiceBudget::total_depenses(const QDate &date_reference) const
{
    if (!est_pret() || !date_reference.isValid()) {
        return 0;
    }
    const PeriodeBudgetaire periode = periode_courante(date_reference);
    if (!periode.est_valide()) {
        return 0;
    }
    return m_depot_transaction->total_depenses_periode(periode.debut(), periode.fin());
}

qint64 ServiceBudget::reste_a_depenser(const QDate &date_reference,
                                         bool *lecture_reussie) const
{
    if (lecture_reussie) *lecture_reussie = false;
    if (!est_pret() || !date_reference.isValid()) return 0;

    // On repart des progressions : c'est le calcul que la page Budgets affiche deja, ligne par
    // ligne. Le recalculer ici ferait une seconde source de verite.
    bool lecture = false;
    const QList<ProgressionBudget> suivis = progressions(date_reference, &lecture);
    if (!lecture) return 0;
    qint64 reste = 0;
    for (const ProgressionBudget &suivi : suivis) {
        // Un depassement compte en negatif : « reste a depenser » de l'ensemble = plafonds
        // moins depenses, depassements compris. Une somme bornee a 0 cacherait un budget
        // rouge derriere un budget vert.
        reste += suivi.reste();
    }
    if (lecture_reussie) *lecture_reussie = true;
    return reste;
}

ServiceBudget::CategorieConsommee
ServiceBudget::categorie_la_plus_consommee(const QDate &date_reference) const
{
    CategorieConsommee resultat;
    if (!est_pret() || !date_reference.isValid()) {
        return resultat;
    }
    const PeriodeBudgetaire periode = periode_courante(date_reference);
    if (!periode.est_valide()) {
        return resultat;
    }

    // Le depot trie deja du plus gros au plus petit : on ne lit que la premiere ligne.
    const QList<QPair<int, qint64> > totaux =
        m_depot_transaction->totaux_par_categorie(periode.debut(), periode.fin());
    if (totaux.isEmpty()) {
        return resultat;
    }

    resultat.id = totaux.first().first;
    resultat.montant = totaux.first().second;

    // Le nom vient du depot des categories ; sans lui (service construit sans cette
    // dependance), on garde l'identifiant et le montant, et le nom reste vide.
    if (m_depot_categorie != nullptr) {
        const QList<Categorie> categories = m_depot_categorie->lister();
        for (const Categorie &categorie : categories) {
            if (categorie.id == resultat.id) {
                resultat.nom = categorie.nom;
                break;
            }
        }
    }
    return resultat;
}

Resultat ServiceBudget::valider(QString *nom, qint64 plafond,
                                QList<int> *categories_ids) const
{
    // RM-B1 : les espaces de début et de fin sont retirés AVANT toute autre vérification.
    *nom = nom->trimmed();
    if (nom->isEmpty()) {
        return Resultat::erreur(tr("Le nom du budget est obligatoire."));
    }

    if (nom->length() > NOM_LONGUEUR_MAX) {
        return Resultat::erreur(
            tr("Le nom du budget ne peut pas dépasser %1 caractères.")
                .arg(int(NOM_LONGUEUR_MAX)));
    }

    if (plafond <= 0) {
        return Resultat::erreur(tr("Le plafond doit être supérieur à zéro."));
    }

    if (plafond > plafond_max()) {
        return Resultat::erreur(tr("Le plafond est trop grand."));
    }

    // Une même catégorie cochée deux fois n'a pas de sens, et la base la refuserait (clé
    // primaire de la table de liaison) : on retire les doublons en gardant l'ordre.
    QList<int> sans_doublons;
    QSet<int> deja_vues;
    for (int id : *categories_ids) {
        // Un identifiant qui n'existe pas (999, 0 ou négatif) n'est pas refusé ici : la base
        // le refuse, la transaction annule, et c'est le message 6 de la fiche qui sort. Un
        // seul cas d'erreur, un seul message — c'est ce que la fiche demande.
        if (!deja_vues.contains(id)) {
            deja_vues.insert(id);
            sans_doublons.append(id);
        }
    }
    if (sans_doublons.isEmpty()) {
        return Resultat::erreur(tr("Choisissez au moins une catégorie."));
    }

    *categories_ids = sans_doublons;
    return Resultat::ok();
}

Resultat ServiceBudget::enregistrer_en_transaction(const Budget &budget, bool est_creation)
{
    const Resultat echec = Resultat::erreur(
        tr("Impossible d'enregistrer le budget. Vérifiez que les catégories choisies "
           "existent encore."));

    if (!m_gestionnaire->commencer()) {
        return Resultat::erreur(tr("Impossible de démarrer l'enregistrement."));
    }

    int id = budget.id;
    bool reussi = false;
    if (est_creation) {
        id = m_depot_budget->inserer(budget);
        reussi = (id != 0);
    } else {
        reussi = m_depot_budget->mettre_a_jour(budget);
    }

    // Au premier échec on ANNULE : un budget écrit sans ses catégories ne doit jamais
    // rester en base.
    if (!reussi) {
        m_gestionnaire->annuler();
        return echec;
    }

    if (!m_gestionnaire->valider()) {
        m_gestionnaire->annuler();
        return Resultat::erreur(tr("Impossible de terminer l'enregistrement."));
    }

    // Le signal part APRÈS valider() : les pages qui se rechargent voient les données
    // définitives (RT-17).
    emit budgets_modifies();
    return Resultat::ok(id);
}

// ----------------------------------------------------------------------------
// S11b — les donnees des deux graphiques (BO-1)
// ----------------------------------------------------------------------------

QList<ServiceBudget::DepenseCategorie>
ServiceBudget::depenses_par_categorie(const QDate &date_reference, bool *lecture_reussie) const
{
    if (lecture_reussie) *lecture_reussie = false;
    QList<DepenseCategorie> resultat;
    if (!est_pret() || !date_reference.isValid()) {
        return resultat;
    }
    const PeriodeBudgetaire periode = periode_courante(date_reference);
    if (!periode.est_valide()) {
        return resultat;
    }

    // La meme lecture que categorie_la_plus_consommee(), et la meme exclusion de la
    // categorie 0 : le camember est la version « toutes les parts » de ce chiffre-la.
    bool lecture_sql_reussie = false;
    const QList<QPair<int, qint64> > totaux =
        m_depot_transaction->totaux_par_categorie(periode.debut(), periode.fin(), &lecture_sql_reussie);
    if (!lecture_sql_reussie) return resultat;
    if (lecture_reussie) *lecture_reussie = true;

    // Les noms, une seule fois pour toutes les parts (le depot ne connait que des ids).
    QHash<int, Categorie> categories_par_id;
    if (m_depot_categorie != nullptr) {
        const QList<Categorie> categories = m_depot_categorie->lister();
        for (const Categorie &categorie : categories) {
            categories_par_id.insert(categorie.id, categorie);
        }
    }

    for (const QPair<int, qint64> &ligne : totaux) {
        if (ligne.first == 0 || ligne.second <= 0) {
            continue;
        }
        const Categorie categorie = categories_par_id.value(ligne.first);
        DepenseCategorie part;
        part.id = ligne.first;
        part.nom = categorie.nom;
        part.couleur = categorie.couleur;
        part.montant = ligne.second;
        resultat.append(part);
    }
    return resultat;
}

QList<ServiceBudget::TotauxMois>
ServiceBudget::totaux_par_mois(const QDate &date_reference, int nombre_mois) const
{
    QList<TotauxMois> resultat;
    if (!est_pret() || !date_reference.isValid() || nombre_mois <= 0) {
        return resultat;
    }
    // Six mois par defaut, et jamais plus de vingt-quatre : un graphique en barres qui
    // couvrirait cinq ans ne se lirait pas dans une fenetre de 960 px.
    const int borne = qMin(nombre_mois, 24);
    const QDate premier_mois(date_reference.year(), date_reference.month(), 1);

    // Les mois, du plus ancien au plus recent : c'est l'ordre de lecture du graphique.
    for (int i = borne - 1; i >= 0; --i) {
        const QDate debut = premier_mois.addMonths(-i);
        TotauxMois mois;
        mois.debut = debut;
        mois.annee = debut.year();
        mois.mois = debut.month();
        resultat.append(mois);
    }

    // UNE lecture pour tout l'intervalle, puis un tri par mois en memoire : le depot
    // n'a pas d'agregat par mois, et en ajouter un serait une requete SQL nouvelle.
    FiltreTransactions filtre;
    filtre.date_min = resultat.first().debut;
    filtre.date_max = premier_mois.addMonths(1).addDays(-1);
    const QList<Transaction> operations = m_depot_transaction->lister(filtre);

    for (const Transaction &operation : operations) {
        if (!operation.date_operation.isValid()) {
            continue;
        }
        for (TotauxMois &mois : resultat) {
            if (mois.annee != operation.date_operation.year()
                || mois.mois != operation.date_operation.month()) {
                continue;
            }
            qint64 &total = operation.type == TypeTransaction::revenu ? mois.revenus : mois.depenses;
            bool &depasse = operation.type == TypeTransaction::revenu ? mois.revenus_debordement : mois.depenses_debordement;
            const qint64 montant = operation.montant;
            if (!depasse) {
                if ((montant > 0 && total > std::numeric_limits<qint64>::max() - montant)
                    || (montant < 0 && total < std::numeric_limits<qint64>::min() - montant)) {
                    depasse = true;
                } else {
                    total += montant;
                }
            }
            break;
        }
    }
    return resultat;
}

ServiceBudget::TotauxPeriode ServiceBudget::totaux_periode(
    const QDate &date_reference, bool *lecture_reussie) const
{
    if (lecture_reussie) *lecture_reussie = false;
    TotauxPeriode totaux;
    if (!est_pret() || !date_reference.isValid()) {
        return totaux;
    }
    return totaux_de(periode_courante(date_reference), lecture_reussie);
}

ServiceBudget::TotauxPeriode ServiceBudget::totaux_periode_precedente(
    const QDate &date_reference, bool *lecture_reussie) const
{
    if (lecture_reussie) *lecture_reussie = false;
    TotauxPeriode totaux;
    if (!est_pret() || !date_reference.isValid()) {
        return totaux;
    }
    const PeriodeBudgetaire courante = periode_courante(date_reference);
    if (!courante.est_valide()) {
        return totaux;
    }
    return totaux_de(courante.precedente(), lecture_reussie);
}

ServiceBudget::TotauxPeriode ServiceBudget::totaux_de(
    const PeriodeBudgetaire &periode, bool *lecture_reussie) const
{
    if (lecture_reussie) *lecture_reussie = false;
    TotauxPeriode totaux;
    if (!est_pret() || !periode.est_valide()) return totaux;

    totaux.debut = periode.debut();
    totaux.fin = periode.fin();

    // Une seule lecture pour tout l'intervalle (le depot n'a pas d'agregat « revenus ») :
    // c'est la fonction de lecture qui existe deja, aucun SQL nouveau n'est ecrit ici.
    FiltreTransactions filtre;
    filtre.date_min = totaux.debut;
    filtre.date_max = totaux.fin;
    bool lecture = false;
    const QList<Transaction> operations = m_depot_transaction->lister(filtre, &lecture);
    if (!lecture) return TotauxPeriode();

    for (const Transaction &operation : operations) {
        // Une operation sans date ne peut pas appartenir a une periode : elle est ignoree,
        // comme dans totaux_par_mois().
        if (!operation.date_operation.isValid()) {
            continue;
        }
        if (operation.type == TypeTransaction::revenu) {
            totaux.revenus += operation.montant;
        } else {
            totaux.depenses += operation.montant;
        }
        ++totaux.nombre_operations;
    }
    if (lecture_reussie) *lecture_reussie = true;
    return totaux;
}

// ---------------------------------------------------------------------------
// Sprint 07 (N-6) : ce que cette depense vient de faire franchir
// ---------------------------------------------------------------------------
bool ServiceBudget::concerne_la_periode_courante(const QDate &date_operation,
                                               const QDate &date_reference) const
{
    // « Periode courante » = celle de la reference (le jour, sauf dans les tests). Comparer
    // les DEBUTS suffit : deux periodes differentes commencent a deux dates differentes.
    const QDate reference = date_reference.isValid() ? date_reference : QDate::currentDate();
    const PeriodeBudgetaire periode_operation = periode_courante(date_operation);
    const PeriodeBudgetaire periode_reference = periode_courante(reference);
    return periode_operation.est_valide() && periode_reference.est_valide()
           && periode_operation.debut() == periode_reference.debut();
}

bool ServiceBudget::verdict_pour_budget(const ProgressionBudget &suivi, int pourcentage_avant,
                                         const QString &cle, AlerteBudget *alerte)
{
    if (alerte == nullptr) {
        return false;
    }

    const int pourcentage_apres = suivi.pourcentage();

    if (suivi.est_depasse()) {
        // Depassement : signale a CHAQUE depense qui laisse le budget au-dessus de son
        // plafond. Un utilisateur qui continue de depenser doit le savoir a chaque fois.
        alerte->budget_id = suivi.budget.id;
        alerte->nom = suivi.budget.nom;
        alerte->type = AlerteBudget::Type::depassement;
        alerte->pourcentage = pourcentage_apres;
        alerte->depassement = -suivi.reste();   // reste() est negatif quand c'est depasse
        m_alertes_80.insert(cle);               // le seuil de 80 est franchi aussi
        return true;
    }

    // Le seuil de 80 ne se dit qu'UNE fois par budget et par periode : c'est ce qui evite
    // qu'une serie de petites depenses fasse pleuvoir une alerte a chaque enregistrement.
    if (pourcentage_apres >= seuil_alerte() && pourcentage_avant < seuil_alerte()
        && !m_alertes_80.contains(cle)) {
        alerte->budget_id = suivi.budget.id;
        alerte->nom = suivi.budget.nom;
        alerte->type = AlerteBudget::Type::seuil_80;
        alerte->pourcentage = pourcentage_apres;
        alerte->depassement = 0;
        m_alertes_80.insert(cle);
        return true;
    }
    return false;
}

QList<AlerteBudget> ServiceBudget::alertes_de_depense(TypeTransaction type, int categorie_id,
                                                     qint64 montant, const QDate &date_operation,
                                                     const QDate &date_reference)
{
    QList<AlerteBudget> alertes;

    // Un revenu n'a pas de plafond a franchir, un montant nul ne deplace rien, et une
    // categorie inconnue ne peut appartenir a aucun budget : trois sorties silencieuses.
    if (!est_pret() || type != TypeTransaction::depense || montant <= 0 || categorie_id <= 0) {
        return alertes;
    }
    if (!date_operation.isValid()) {
        return alertes;
    }

    // La reference est le jour courant par defaut. L'interface ne la passe pas ; les tests
    // la passent pour ne pas dependre de la date du poste qui les execute.
    if (!concerne_la_periode_courante(date_operation, date_reference)) {
        return alertes;   // cas limite de la fiche : operation hors de la periode en cours
    }

    const PeriodeBudgetaire periode = periode_courante(date_operation);
    const QList<ProgressionBudget> suivis = progressions(date_operation);
    for (const ProgressionBudget &suivi : suivis) {
        // Un budget peut couvrir plusieurs categories ; il ne reagit qu'aux siennes.
        if (!suivi.budget.categories_ids.contains(categorie_id)) {
            continue;
        }
        if (suivi.budget.plafond <= 0) {
            continue;   // budget sans plafond : aucune echelle, donc aucun franchissement
        }

        // progressions() compte DEJA la depense : l'etat d'avant est le meme suivi, moins
        // le montant. On reutilise ProgressionBudget plutot que de recalculer un
        // pourcentage a la main : deux arrondis differents finiraient par se contredire.
        ProgressionBudget avant = suivi;
        avant.depense = suivi.depense - montant;
        const int pourcentage_avant = qMax(0, avant.pourcentage());

        const QString cle = QStringLiteral("%1/%2").arg(suivi.budget.id).arg(
            periode.debut().toString(Qt::ISODate));

        AlerteBudget alerte;
        if (verdict_pour_budget(suivi, pourcentage_avant, cle, &alerte)) {
            alertes.append(alerte);
        }
    }

    return alertes;
}
