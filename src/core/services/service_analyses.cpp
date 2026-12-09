// ----------------------------------------------------------------------------
// service_analyses.cpp
// Rôle : calculs purs d'analyse et seuils du calendrier (S10).
// Module : S10 (N-3, N-4)   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
#include "service_analyses.h"
#include <QMap>
#include <QSet>
#include <algorithm>
#include <cmath>
#include <limits>

namespace {
bool valide(const Transaction &t, const QDate &reference)
{
    return t.date_operation.isValid() && t.date_operation <= reference && t.montant > 0;
}
bool ajouter_sans_debordement(qint64 &a, qint64 b)
{
    const qint64 maximum = std::numeric_limits<qint64>::max();
    if (b > maximum - a) { return false; }
    a += b;
    return true;
}
qint64 arrondir_borne(long double valeur)
{
    const long double maxi = static_cast<long double>(std::numeric_limits<qint64>::max());
    const long double mini = static_cast<long double>(std::numeric_limits<qint64>::min());
    if (valeur >= maxi) {
        return std::numeric_limits<qint64>::max();
    }
    if (valeur <= mini) {
        return std::numeric_limits<qint64>::min();
    }
    return static_cast<qint64>(std::round(valeur));
}
ServiceAnalyses::Variation variation(qint64 courant, qint64 precedent)
{
    ServiceAnalyses::Variation r;
    if (precedent <= 0) {
        return r;
    }
    r.disponible = true;
    r.actuel = courant;
    r.precedent = precedent;
    r.difference = courant - precedent;
    const long double pourcentage = static_cast<long double>(r.difference) * 100 / precedent;
    if (pourcentage >= static_cast<long double>(std::numeric_limits<qint64>::max()) ||
        pourcentage <= static_cast<long double>(std::numeric_limits<qint64>::min())) { return ServiceAnalyses::Variation(); }
    r.pourcentage = arrondir_borne(pourcentage);
    return r;
}
QDate debut_mois(const QDate &date)
{
    return QDate(date.year(), date.month(), 1);
}
}

bool ServiceAnalyses::donnees_suffisantes(const QList<Transaction> &transactions,
                                           const QDate &reference)
{
    if (!reference.isValid()) {
        return false;
    }
    QDate premier, dernier;
    int nombre = 0;
    for (const Transaction &t : transactions) {
        if (!valide(t, reference)) {
            continue;
        }
        ++nombre;
        if (!premier.isValid() || t.date_operation < premier) {
            premier = t.date_operation;
        }
        if (!dernier.isValid() || t.date_operation > dernier) {
            dernier = t.date_operation;
        }
    }
    return nombre >= 10 && premier.daysTo(dernier) >= 14;
}

ServiceAnalyses::Variation ServiceAnalyses::comparer_mois(
    const QList<Transaction> &transactions, const QDate &reference)
{
    if (!donnees_suffisantes(transactions, reference)) {
        return Variation();
    }
    const QDate courant = debut_mois(reference), precedent = courant.addMonths(-1);
    const QDate fin_precedent = precedent.addDays(qMin(reference.day(), precedent.daysInMonth()) - 1);
    qint64 total_courant = 0, total_precedent = 0;
    for (const Transaction &t : transactions) {
        if (!valide(t, reference) || t.type != TypeTransaction::depense) {
            continue;
        }
        if (t.date_operation >= courant) {
            if (!ajouter_sans_debordement(total_courant, t.montant)) { return Variation(); }
        } else if (t.date_operation >= precedent && t.date_operation <= fin_precedent) {
            if (!ajouter_sans_debordement(total_precedent, t.montant)) { return Variation(); }
        }
    }
    return variation(total_courant, total_precedent);
}

ServiceAnalyses::Jour ServiceAnalyses::jour_plus_depensier(
    const QList<Transaction> &transactions, const QDate &reference)
{
    Jour resultat;
    if (!donnees_suffisantes(transactions, reference)) {
        return resultat;
    }
    qint64 totaux[7] = {};
    for (const Transaction &t : transactions) {
        if (valide(t, reference) && t.type == TypeTransaction::depense) {
            const int index = t.date_operation.dayOfWeek() - 1;
            if (!ajouter_sans_debordement(totaux[index], t.montant)) { return Jour(); }
        }
    }
    bool egalite = false;
    for (int i = 0; i < 7; ++i) {
        if (totaux[i] > resultat.total) {
            resultat.total = totaux[i]; resultat.jour_semaine = i + 1; egalite = false;
        } else if (totaux[i] > 0 && totaux[i] == resultat.total) {
            egalite = true;
        }
    }
    resultat.disponible = resultat.total > 0 && !egalite;
    return resultat;
}

ServiceAnalyses::Categorie ServiceAnalyses::categorie_en_hausse(
    const QList<Transaction> &transactions, const QDate &reference)
{
    Categorie resultat;
    if (!donnees_suffisantes(transactions, reference)) {
        return resultat;
    }
    const QDate courant = debut_mois(reference), precedent = courant.addMonths(-1);
    const QDate fin_precedent = precedent.addDays(qMin(reference.day(), precedent.daysInMonth()) - 1);
    QMap<int, qint64> avant, maintenant;
    QSet<int> categories;
    for (const Transaction &t : transactions) {
        if (!valide(t, reference) || t.type != TypeTransaction::depense || t.categorie_id <= 0
            || t.date_operation < precedent) {
            continue;
        }
        if (t.date_operation < courant && t.date_operation > fin_precedent) {
            continue;
        }
        categories.insert(t.categorie_id);
        QMap<int, qint64> &totaux = t.date_operation >= courant ? maintenant : avant;
        if (!ajouter_sans_debordement(totaux[t.categorie_id], t.montant)) { return Categorie(); }
    }
    if (categories.size() < 2) {
        return resultat;
    }
    for (int id : categories) {
        const Variation candidate = variation(maintenant.value(id), avant.value(id));
        if (candidate.disponible && candidate.difference > 0 &&
            (!resultat.disponible || candidate.difference > resultat.variation.difference ||
             (candidate.difference == resultat.variation.difference && id < resultat.id))) {
            resultat.disponible = true; resultat.id = id; resultat.variation = candidate;
        }
    }
    return resultat;
}

ServiceAnalyses::Projection ServiceAnalyses::projection_mensuelle(
    const QList<Transaction> &transactions, const QDate &reference)
{
    Projection r;
    if (!donnees_suffisantes(transactions, reference)) {
        return r;
    }
    qint64 depenses = 0;
    const QDate debut = debut_mois(reference);
    for (const Transaction &t : transactions) {
        if (valide(t, reference) && t.type == TypeTransaction::depense && t.date_operation >= debut) {
            if (!ajouter_sans_debordement(depenses, t.montant)) { return Projection(); }
        }
    }
    if (depenses == 0) {
        return r;
    }
    r.jours_ecoules = reference.day(); r.jours_mois = reference.daysInMonth();
    const long double projection = static_cast<long double>(depenses) * r.jours_mois / r.jours_ecoules;
    if (projection >= static_cast<long double>(std::numeric_limits<qint64>::max())) { return Projection(); }
    r.montant = arrondir_borne(projection);
    r.disponible = true;
    return r;
}

int ServiceAnalyses::niveau(qint64 montant, const QList<DepenseJour> &jours)
{
    if (montant <= 0) {
        return 0;
    }
    QList<qint64> montants;
    for (const DepenseJour &jour : jours) {
        if (jour.montant > 0) {
            montants.append(jour.montant);
        }
    }
    if (montants.isEmpty()) {
        return 1;
    }
    std::sort(montants.begin(), montants.end());
    const int n = montants.size();
    for (int quartile = 1; quartile <= 3; ++quartile) {
        const int rang = (quartile * n + 3) / 4 - 1;
        if (montant <= montants[rang]) {
            return quartile;
        }
    }
    return 4;
}
