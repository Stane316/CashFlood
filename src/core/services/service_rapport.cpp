#include "service_rapport.h"

#include <algorithm>
#include "core/formatage_montant.h"
#include "core/variation_periode.h"

ServiceRapport::ServiceRapport(ServiceBudget *budgets) : m_budgets(budgets) {}

bool ServiceRapport::construire(const QDate &reference, DonneesRapport *donnees,
                                QString *erreur) const
{
    if (erreur) erreur->clear();
    if (!donnees) {
        if (erreur) *erreur = QStringLiteral("Le résultat du rapport n’a pas été fourni.");
        return false;
    }
    *donnees = DonneesRapport();
    if (!m_budgets || !reference.isValid()) {
        if (erreur) *erreur = QStringLiteral("Le service du rapport ou la période est indisponible.");
        return false;
    }

    DonneesRapport resultat;
    resultat.periode = m_budgets->periode_courante(reference);
    if (!resultat.periode.est_valide()) {
        if (erreur) *erreur = QStringLiteral("La période budgétaire demandée est invalide.");
        return false;
    }

    bool lecture_courante = false;
    resultat.courant = m_budgets->totaux_periode(resultat.periode.debut(), &lecture_courante);
    if (!lecture_courante) {
        if (erreur) *erreur = QStringLiteral("Impossible de lire les transactions de la période.");
        return false;
    }
    bool lecture_precedente = false;
    resultat.precedent = m_budgets->totaux_periode_precedente(resultat.periode.debut(),
                                                               &lecture_precedente);
    if (!lecture_precedente) {
        if (erreur) *erreur = QStringLiteral("Impossible de lire les transactions de la période précédente.");
        return false;
    }
    resultat.comparaison_disponible = !resultat.precedent.est_vide();
    if (resultat.comparaison_disponible) {
        resultat.variation_revenus = texte_variation_periode(resultat.courant.revenus,
                                                              resultat.precedent.revenus);
        resultat.variation_depenses = texte_variation_periode(resultat.courant.depenses,
                                                               resultat.precedent.depenses);
        resultat.variation_flux = QStringLiteral("Période précédente : %1")
            .arg(formater_montant(resultat.precedent.flux_net()));
    }

    bool lecture_reste = false;
    resultat.budget_restant = m_budgets->reste_a_depenser(resultat.periode.debut(),
                                                           &lecture_reste);
    if (!lecture_reste) {
        if (erreur) *erreur = QStringLiteral("Impossible de lire la progression des budgets.");
        return false;
    }

    bool lecture_categories = false;
    const QList<ServiceBudget::DepenseCategorie> categories =
        m_budgets->depenses_par_categorie(resultat.periode.debut(), &lecture_categories);
    if (!lecture_categories) {
        if (erreur) *erreur = QStringLiteral("Impossible de lire les dépenses par catégorie.");
        return false;
    }
    resultat.nombre_categories = categories.size();
    const int categories_affichees = qMin(5, categories.size());
    for (int i = 0; i < categories_affichees; ++i) {
        const ServiceBudget::DepenseCategorie &source = categories.at(i);
        CategorieRapport ligne;
        ligne.id = source.id;
        ligne.nom = source.nom;
        ligne.couleur = source.couleur;
        ligne.montant = source.montant;
        resultat.categories.append(ligne);
    }
    resultat.autres_categories = qMax(0, categories.size() - categories_affichees);

    bool lecture_budgets = false;
    const QList<ProgressionBudget> progressions =
        m_budgets->progressions(resultat.periode.debut(), &lecture_budgets);
    if (!lecture_budgets) {
        if (erreur) *erreur = QStringLiteral("Impossible de lire les budgets de la période.");
        return false;
    }
    resultat.nombre_budgets = progressions.size();
    QList<ProgressionBudget> triees = progressions;
    std::stable_sort(triees.begin(), triees.end(), [](const ProgressionBudget &a,
                                                       const ProgressionBudget &b) {
        if (a.depense != b.depense) return a.depense > b.depense;
        const int nom = QString::compare(a.budget.nom, b.budget.nom, Qt::CaseInsensitive);
        return nom == 0 ? a.budget.id < b.budget.id : nom < 0;
    });
    const int budgets_affiches = qMin(5, triees.size());
    for (int i = 0; i < budgets_affiches; ++i) {
        const ProgressionBudget &source = triees.at(i);
        BudgetRapport ligne;
        ligne.id = source.budget.id;
        ligne.nom = source.budget.nom;
        ligne.plafond = source.budget.plafond;
        ligne.consomme = source.depense;
        ligne.pourcentage = source.pourcentage();
        resultat.budgets.append(ligne);
    }
    resultat.autres_budgets = qMax(0, progressions.size() - budgets_affiches);

    *donnees = resultat;
    return true;
}
