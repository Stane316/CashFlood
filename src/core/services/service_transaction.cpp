// ----------------------------------------------------------------------------
// service_transaction.cpp
// Role : appliquer les regles metier des transactions, puis deleguer au depot.
// Module : M4 (transactions) Exigences : EX-T1 a EX-T5, EX-R2, RM-T1 a RM-T4
// Auteur : Flavia Date : 02/12/2026
// ----------------------------------------------------------------------------
#include "service_transaction.h"

#include <QHash>

#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/texte_recherche.h"

namespace
{
// RM-T1 : montant entier strictement positif, au plus 1 000 000 000 000.
const qint64 MONTANT_MAXIMUM = Q_INT64_C(1000000000000);

// RM-T3 : description facultative, 200 caracteres au plus apres nettoyage.
const int LONGUEUR_DESCRIPTION_MAXIMUM = 200;
}

ServiceTransaction::ServiceTransaction(DepotTransaction *depotTransaction,
                                       DepotCompte *depotCompte,
                                       DepotCategorie *depotCategorie,
                                       QObject *parent,
                                       GestionnaireBase *gestionnaire)
    : QObject(parent)
    , m_depotTransaction(depotTransaction)
    , m_depotCompte(depotCompte)
    , m_depotCategorie(depotCategorie)
    , m_gestionnaire(gestionnaire)
{
}

QList<Transaction> ServiceTransaction::rechercher(const FiltreTransactions &filtre) const
{
    // Etape 1 : SQL. Le depot applique les criteres STRUCTURES et ignore le texte (E6) : il
    // retire donc deja le plus gros, et l'ordre de la fiche M4 (date decroissante) est celui
    // de la liste rendue.
    const QList<Transaction> candidates = m_depotTransaction->lister(filtre);

    // Etape 2 : le texte, en C++. SQLite ne compare sans casse que l'ASCII (COLLATE NOCASE) :
    // « cafe » n'y trouverait jamais « Café ». C'est la normalisation partagee qui decide,
    // des deux cotes de la comparaison.
    const QStringList mots = mots_de_recherche(filtre.texte);
    if (mots.isEmpty()) {
        return candidates;   // pas de texte : rien a retirer, l'ordre du depot est conserve
    }

    // Les noms sont lus UNE fois pour toute la recherche, puis consultes par identifiant :
    // sans cela, on interrogerait la base une fois par transaction candidate (piege du N+1,
    // le meme que celui documente dans ServiceBudget).
    QHash<int, QString> noms_comptes;
    const QList<Compte> comptes = m_depotCompte->lister();
    for (const Compte &compte : comptes) {
        noms_comptes.insert(compte.id, normaliser_pour_recherche(compte.nom));
    }

    QHash<int, QString> noms_categories;
    const QList<Categorie> categories = m_depotCategorie->lister();
    for (const Categorie &categorie : categories) {
        noms_categories.insert(categorie.id, normaliser_pour_recherche(categorie.nom));
    }

    QList<Transaction> trouvees;
    trouvees.reserve(candidates.size());
    for (const Transaction &transaction : candidates) {
        // Un seul texte regroupe les trois champs cherches : « nocturne transport » peut donc
        // prendre un mot dans la description et l'autre dans la categorie. value() sur un
        // identifiant inconnu rend un texte vide : aucun plantage possible.
        const QString texte_parcouru =
            normaliser_pour_recherche(transaction.description) + QLatin1Char(' ')
            + noms_categories.value(transaction.categorie_id) + QLatin1Char(' ')
            + noms_comptes.value(transaction.compte_id);

        // Tous les mots doivent apparaitre (ET), dans n'importe quel ordre. Un mot peut
        // n'etre qu'un morceau : « caf » trouve « cafe », « lectri » trouve « electricite ».
        bool tous_presents = true;
        for (const QString &mot : mots) {
            if (!texte_parcouru.contains(mot)) {
                tous_presents = false;
                break;
            }
        }
        if (tous_presents) {
            trouvees.append(transaction);
        }
    }

    return trouvees;
}

Resultat ServiceTransaction::valider_filtre(const FiltreTransactions &filtre) const
{
    // RM-R1. L'ordre des controles est celui de la fiche M6 (2.4) : les montants d'abord
    // (c'est la saisie la plus fautee), puis les dates, puis la comparaison des deux bornes.
    if (filtre.montant_min < 0 || filtre.montant_max < 0) {
        return Resultat::erreur(tr("Les montants doivent être positifs."));
    }

    // Une date invalide veut dire « pas de borne » : une seule date ne peut donc jamais etre
    // incoherente (recette : « Du 06/11 » tout seul est un filtre parfaitement valide).
    if (filtre.date_min.isValid() && filtre.date_max.isValid() &&
        filtre.date_min > filtre.date_max) {
        return Resultat::erreur(tr("La date de début doit précéder la date de fin."));
    }

    // 0 veut dire « pas de borne » : on ne compare que si les DEUX bornes sont utilisees.
    // Sans cette precaution, un montant maximum de 1 000 serait compare a 0 et refuse.
    if (filtre.montant_min != 0 && filtre.montant_max != 0
        && filtre.montant_min > filtre.montant_max) {
        return Resultat::erreur(
            tr("Le montant minimum ne peut pas dépasser le montant maximum."));
    }

    return Resultat::ok();
}

Resultat ServiceTransaction::ajouter(const Transaction &transaction)
{
    if (m_import_lot_actif) {
        return Resultat::erreur(tr("Une importation groupée est en cours."));
    }
    const Resultat verification = valider(transaction);
    if (!verification.est_succes())
    {
        return verification;
    }

    // L'identifiant est donne par la base, pas par l'appelant.
    Transaction a_enregistrer = transaction;
    a_enregistrer.id = 0;
    a_enregistrer.description = transaction.description.trimmed();

    const int id = m_depotTransaction->inserer(a_enregistrer);
    if (id == 0)
    {
        return Resultat::erreur(tr("Impossible d'enregistrer la transaction."));
    }

    emit transactions_modifiees();          // S6 : un signal, apres le succes
    // Sprint 07 : la fenetre a besoin de la transaction pour interroger les budgets. On
    // l'emet APRES transactions_modifiees, pour que les listes soient deja a jour.
    Transaction enregistree = a_enregistrer;
    enregistree.id = id;
    emit transaction_ajoutee(enregistree);
    return Resultat::ok(id);
}

Resultat ServiceTransaction::commencer_import_lot(const QList<Transaction> &transactions)
{
    if (m_gestionnaire == nullptr || m_depotTransaction == nullptr) {
        return Resultat::erreur(tr("L’import groupé des transactions n’est pas initialisé."));
    }
    if (m_import_lot_actif) {
        return Resultat::erreur(tr("Un import groupé est déjà en cours."));
    }
    if (transactions.isEmpty()) {
        return Resultat::erreur(tr("Aucune transaction valide à importer."));
    }

    // Valider tout le lot avant la première écriture. Une ligne métier invalide ne peut donc
    // jamais laisser un préfixe du fichier dans la base.
    QList<Transaction> preparees;
    preparees.reserve(transactions.size());
    for (int i = 0; i < transactions.size(); ++i) {
        const Transaction &transaction = transactions.at(i);
        const Resultat verification = valider(transaction);
        if (!verification.est_succes()) {
            return Resultat::erreur(tr("Ligne %1 : %2").arg(i + 1).arg(verification.message()));
        }
        Transaction copie = transaction;
        copie.id = 0;
        copie.description = transaction.description.trimmed();
        preparees.append(copie);
    }
    if (!m_gestionnaire->commencer_lot()) {
        return Resultat::erreur(tr("Impossible de démarrer l’import transactionnel."));
    }
    m_import_lot = preparees;
    m_import_lot_index = 0;
    m_import_lot_actif = true;
    return Resultat::ok(m_import_lot.size());
}

Resultat ServiceTransaction::continuer_import_lot(int maximum_par_etape, bool *termine)
{
    if (termine == nullptr || !m_import_lot_actif || maximum_par_etape <= 0) {
        return Resultat::erreur(tr("L’import groupé n’est pas actif ou l’étape est invalide."));
    }
    const int fin = qMin(m_import_lot.size(), m_import_lot_index + maximum_par_etape);
    while (m_import_lot_index < fin) {
        if (m_depotTransaction->inserer(m_import_lot.at(m_import_lot_index)) == 0) {
            const int ligne = m_import_lot_index + 1;
            const bool annule = m_gestionnaire->annuler_lot();
            m_import_lot.clear();
            m_import_lot_index = 0;
            m_import_lot_actif = false;
            *termine = true;
            return Resultat::erreur(
                annule ? tr("L’import a échoué à la ligne %1 ; aucune transaction n’a été ajoutée.")
                             .arg(ligne)
                       : tr("L’import a échoué à la ligne %1 et le retour arrière doit être vérifié.")
                             .arg(ligne));
        }
        ++m_import_lot_index;
    }
    if (m_import_lot_index < m_import_lot.size()) {
        *termine = false;
        return Resultat::ok(m_import_lot_index);
    }

    if (!m_gestionnaire->valider_lot()) {
        const bool annule = m_gestionnaire->annuler_lot();
        m_import_lot.clear();
        m_import_lot_index = 0;
        m_import_lot_actif = false;
        *termine = true;
        return Resultat::erreur(
            annule ? tr("La validation de l’import a échoué ; aucune transaction n’a été ajoutée.")
                   : tr("La validation de l’import et son retour arrière ont échoué. Vérifiez la base."));
    }

    const int nombre = m_import_lot.size();
    m_import_lot.clear();
    m_import_lot_index = 0;
    m_import_lot_actif = false;
    *termine = true;
    // Un rafraîchissement unique, après commit. Pas de transaction_ajoutee par ligne.
    emit transactions_modifiees();
    return Resultat::ok(nombre);
}

Resultat ServiceTransaction::annuler_import_lot()
{
    if (!m_import_lot_actif || m_gestionnaire == nullptr) {
        return Resultat::erreur(tr("Aucun import groupé ne peut être annulé."));
    }
    const bool annule = m_gestionnaire->annuler_lot();
    m_import_lot.clear();
    m_import_lot_index = 0;
    m_import_lot_actif = false;
    return annule ? Resultat::ok()
                  : Resultat::erreur(tr("Le retour arrière de l’import a échoué. Vérifiez la base."));
}

Resultat ServiceTransaction::ajouter_lot(const QList<Transaction> &transactions)
{
    const Resultat depart = commencer_import_lot(transactions);
    if (!depart.est_succes()) {
        return depart;
    }
    bool termine = false;
    return continuer_import_lot(transactions.size(), &termine);
}

Resultat ServiceTransaction::modifier(const Transaction &transaction)
{
    if (m_import_lot_actif) {
        return Resultat::erreur(tr("Une importation groupée est en cours."));
    }
    // Une transaction supprimee entre-temps doit etre refusee, pas recreee.
    if (m_depotTransaction->trouver(transaction.id).id == 0)
    {
        return Resultat::erreur(tr("Cette transaction n'existe plus."));
    }

    const Resultat verification = valider(transaction);
    if (!verification.est_succes())
    {
        return verification;
    }

    Transaction a_enregistrer = transaction;
    a_enregistrer.description = transaction.description.trimmed();

    if (!m_depotTransaction->mettre_a_jour(a_enregistrer))
    {
        return Resultat::erreur(
            tr("Impossible d'enregistrer les modifications de la transaction."));
    }

    emit transactions_modifiees();
    return Resultat::ok();
}

Resultat ServiceTransaction::supprimer(int id)
{
    if (m_import_lot_actif) {
        return Resultat::erreur(tr("Une importation groupée est en cours."));
    }
    if (m_depotTransaction->trouver(id).id == 0)
    {
        return Resultat::erreur(tr("Cette transaction n'existe plus."));
    }

    if (!m_depotTransaction->supprimer(id))
    {
        return Resultat::erreur(tr("Impossible de supprimer la transaction."));
    }

    // Sprint 07 : une suppression DEFINITIVE efface aussi la copie d'une suppression
    // annulable anterieure. Sans cette ligne, « Annuler » pourrait ramener a la vie une
    // transaction que l'utilisateur n'a plus sous les yeux.
    oublier_la_copie();
    emit transactions_modifiees();
    return Resultat::ok();
}

Resultat ServiceTransaction::supprimer_reversiblement(int id)
{
    if (m_import_lot_actif) {
        return Resultat::erreur(tr("Une importation groupée est en cours."));
    }
    // On lit la ligne AVANT de la supprimer : apres, il n'y a plus rien a copier.
    const Transaction victime = m_depotTransaction->trouver(id);
    if (victime.id == 0)
    {
        return Resultat::erreur(tr("Cette transaction n'existe plus."));
    }

    if (!m_depotTransaction->supprimer(id))
    {
        return Resultat::erreur(tr("Impossible de supprimer la transaction."));
    }

    // La copie porte l'identifiant d'origine : c'est lui qui rend la restauration
    // identique champ par champ, y compris pour les filtres et la selection de la page.
    m_copie = victime;
    m_a_copie = true;

    emit transactions_modifiees();
    return Resultat::ok(id);
}

Resultat ServiceTransaction::restaurer()
{
    if (m_import_lot_actif) {
        return Resultat::erreur(tr("Une importation groupée est en cours."));
    }
    if (!m_a_copie)
    {
        return Resultat::erreur(tr("Il n'y a plus rien à annuler."));
    }

    // Deux annulations successives ne doivent pas recreer la ligne une seconde fois.
    if (m_depotTransaction->trouver(m_copie.id).id != 0)
    {
        m_a_copie = false;
        return Resultat::erreur(tr("Cette opération existe déjà."));
    }

    const int id = m_depotTransaction->inserer_avec_identifiant(m_copie);
    if (id == 0)
    {
        return Resultat::erreur(tr("Impossible de rétablir l'opération."));
    }

    m_a_copie = false;
    emit transactions_modifiees();
    return Resultat::ok(id);
}

void ServiceTransaction::oublier_la_copie()
{
    m_a_copie = false;
    m_copie = Transaction();
}

Resultat ServiceTransaction::valider(const Transaction &transaction) const
{
    // Garde : un depot nul ne doit pas faire planter l'application (revue 03/12).
    if (m_depotCompte == nullptr || m_depotCategorie == nullptr || m_depotTransaction == nullptr)
    {
        return Resultat::erreur(tr("Le service des transactions n'est pas initialise."));
    }

    // 1. RM-T1 : le montant est toujours positif, le signe vient du type (D-05).
    if (transaction.montant <= 0)
    {
        return Resultat::erreur(tr("Le montant doit être strictement positif."));
    }

    // 2. RM-T1 : borne haute.
    if (transaction.montant > MONTANT_MAXIMUM)
    {
        return Resultat::erreur(tr("Le montant est trop élevé."));
    }

    // 3. RM-T2 : une date future est acceptee (PQ-7), une date invalide non.
    if (!transaction.date_operation.isValid())
    {
        return Resultat::erreur(tr("La date est invalide."));
    }

    // 4. RM-T3 : le compte doit exister.
    if (m_depotCompte->trouver(transaction.compte_id).id == 0)
    {
        return Resultat::erreur(tr("Choisissez un compte existant."));
    }

    // 5. RM-T3 : la categorie doit exister.
    if (m_depotCategorie->trouver(transaction.categorie_id).id == 0)
    {
        return Resultat::erreur(tr("Choisissez une catégorie existante."));
    }

    // 6. RM-T3 : description facultative, 200 caracteres au plus (espaces exclus).
    if (transaction.description.trimmed().size() > LONGUEUR_DESCRIPTION_MAXIMUM)
    {
        return Resultat::erreur(tr("La description ne peut pas dépasser %1 caractères.")
                                    .arg(LONGUEUR_DESCRIPTION_MAXIMUM));
    }

    return Resultat::ok();
}

// S10 : les bornes sont contrôlées par le dépôt ; aucune requête dans l'interface.
bool ServiceTransaction::depenses_par_jour(const QDate &debut, const QDate &fin,
                                           QList<DepenseJour> *resultats) const
{
    return m_depotTransaction && m_depotTransaction->depenses_par_jour(debut, fin, resultats);
}

bool ServiceTransaction::activites_par_jour(const QDate &debut, const QDate &fin,
                                            QList<ActiviteJour> *resultats) const
{
    return m_depotTransaction && m_depotTransaction->activites_par_jour(debut, fin, resultats);
}
