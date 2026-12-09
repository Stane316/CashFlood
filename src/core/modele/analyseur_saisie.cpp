// Rôle : grammaire limitée et explicite pour la saisie rapide S12.
// Module : S12 (N-5)   Auteur : équipe Ca$hfl00d
#include "analyseur_saisie.h"
#include "core/texte_recherche.h"
#include <QMap>
#include <QRegularExpression>
#include <QSet>
#include <limits>

namespace {
void masquer(QString &texte, int debut, int longueur)
{
    for (int i = debut; i < debut + longueur && i < texte.size(); ++i) { texte[i] = QLatin1Char(' '); }
}
QRegularExpression expression(const QString &motif)
{
    return QRegularExpression(motif, QRegularExpression::CaseInsensitiveOption | QRegularExpression::UseUnicodePropertiesOption);
}
qint64 convertir_montant(QString texte, bool *ok)
{
    texte = texte.trimmed().toLower();
    if (texte.startsWith(QLatin1Char('-'))) { *ok = false; return 0; }
    texte.remove(QRegularExpression(QStringLiteral("\\s*(fcfa|f)\\s*$")));
    const bool milliers = texte.endsWith(QLatin1Char('k'));
    if (milliers) { texte.chop(1); }
    texte.remove(QLatin1Char(' ')); texte.remove(QChar(0x00a0)); texte.remove(QChar(0x202f));
    texte.remove(QLatin1Char('.'));
    const QStringList parties = texte.split(QLatin1Char(','));
    if (parties.size() > 2) { *ok = false; return 0; }
    bool entier_ok = false; const qint64 entier = parties[0].toLongLong(&entier_ok);
    if (!entier_ok || entier < 0 || (milliers && entier > std::numeric_limits<qint64>::max() / 1000)) { *ok = false; return 0; }
    qint64 total = milliers ? entier * 1000 : entier;
    if (parties.size() == 2) {
        const QString fraction = parties[1];
        if (fraction.isEmpty() || (milliers && fraction.size() > 3)) { *ok = false; return 0; }
        if (!milliers) {
            for (const QChar c : fraction) { if (c != QLatin1Char('0')) { *ok = false; return 0; } }
            *ok = total > 0; return total;
        }
        bool fraction_ok = false; qint64 valeur = fraction.toLongLong(&fraction_ok);
        if (!fraction_ok) { *ok = false; return 0; }
        for (int i = fraction.size(); i < 3; ++i) { valeur *= 10; }
        if (valeur > std::numeric_limits<qint64>::max() - total) { *ok = false; return 0; }
        total += valeur;
    }
    *ok = total > 0; return total;
}
void recueillir_dates(const QString &source, QString &libre, const QDate &reference,
                      QList<QDate> &dates, QStringList &propositions, QStringList &messages)
{
    const QRegularExpression motif = expression(QStringLiteral(
        "(?<![\\p{L}\\p{N}])(?:avant-hier|hier|aujourd['’]hui|aujourdhui|lundi|mardi|mercredi|jeudi|vendredi|samedi|dimanche|le\\s+\\d{1,2}|\\d{1,2}/\\d{1,2}(?:/\\d{4})?)(?![\\p{L}\\p{N}/])"));
    auto iterateur = motif.globalMatch(source);
    const QStringList jours = {QStringLiteral("lundi"), QStringLiteral("mardi"), QStringLiteral("mercredi"), QStringLiteral("jeudi"), QStringLiteral("vendredi"), QStringLiteral("samedi"), QStringLiteral("dimanche")};
    while (iterateur.hasNext()) {
        const auto m = iterateur.next(); const QString mot = normaliser_pour_recherche(m.captured());
        QDate date;
        if (reference.isValid()) {
            if (mot == QLatin1String("hier")) { date = reference.addDays(-1); }
            else if (mot == QLatin1String("avant-hier")) { date = reference.addDays(-2); }
            else if (mot == QLatin1String("aujourd'hui") || mot == QString::fromUtf8("aujourd’hui") || mot == QLatin1String("aujourdhui")) { date = reference; }
            else if (jours.contains(mot)) {
                int ecart = (reference.dayOfWeek() - (jours.indexOf(mot) + 1) + 7) % 7;
                date = reference.addDays(-(ecart == 0 ? 7 : ecart));
            } else if (mot.startsWith(QLatin1String("le "))) {
                const int jour = mot.mid(3).toInt(); date = QDate(reference.year(), reference.month(), jour);
                if (!date.isValid() || date > reference) { const QDate precedent = reference.addMonths(-1); date = QDate(precedent.year(), precedent.month(), jour); }
            } else {
                const QStringList elements = mot.split(QLatin1Char('/'));
                if (elements.size() >= 2) { date = QDate(elements.size() == 3 ? elements[2].toInt() : reference.year(), elements[1].toInt(), elements[0].toInt()); }
            }
        }
        dates.append(date); propositions << m.captured(); masquer(libre, m.capturedStart(), m.capturedLength());
        if (!date.isValid()) { messages << QObject::tr("Date non valide : %1.").arg(m.captured()); }
    }
}
}
SaisieAnalysee AnalyseurSaisie::analyser(const QString &phrase, const QList<Categorie> &categories, const QDate &reference)
{
    SaisieAnalysee resultat;
    QString libre = phrase;
    resultat.texte_trop_long = phrase.size() > 200;
    QList<QDate> dates;
    if (!resultat.texte_trop_long) { recueillir_dates(phrase, libre, reference, dates, resultat.dates_detectees, resultat.messages); }
    resultat.date_mentionnee = !dates.isEmpty();
    if (dates.size() == 1 && dates.first().isValid()) {
        resultat.date = dates.first();
        if (reference.isValid() && resultat.date > reference) { resultat.messages << QObject::tr("Date future : à vérifier."); }
    } else if (dates.size() > 1) { resultat.messages << QObject::tr("Plusieurs dates trouvées : %1. Précisez laquelle.").arg(resultat.dates_detectees.join(QStringLiteral(" ; "))); }
    const QRegularExpression montant = expression(QStringLiteral("(?<![\\p{L}\\p{N}/])[-+]?(?:\\d{1,3}(?:[ .\\x{00a0}\\x{202f}]\\d{3})+|\\d+)(?:,\\d+)?\\s*(?:k\\b|fcfa\\b|f\\b)?(?![\\p{L}\\p{N}/])"));
    auto montants = montant.globalMatch(libre);
    while (montants.hasNext()) {
        const auto m = montants.next(); const QString trouve = m.captured().trimmed();
        resultat.montants_detectes << trouve; masquer(libre, m.capturedStart(), m.capturedLength());
    }
    if (resultat.montants_detectes.size() == 1) {
        bool ok = false; resultat.montant = convertir_montant(resultat.montants_detectes.first(), &ok);
        resultat.montant_present = ok;
        if (!ok) { resultat.montant = 0; resultat.messages << QObject::tr("Montant invalide : indiquez un montant strictement positif en FCFA entiers."); }
    } else if (resultat.montants_detectes.size() > 1) {
        resultat.messages << QObject::tr("Plusieurs montants trouvés : %1. Précisez lequel.").arg(resultat.montants_detectes.join(QStringLiteral(" ; ")));
    } else { resultat.messages << QObject::tr("Rien à interpréter : indiquez au moins un montant."); }
    if (resultat.texte_trop_long) {
        resultat.messages << QObject::tr("Texte de plus de 200 caractères : seule la recherche de montant a été tentée ; vérifiez la note.");
        resultat.mots_restants = libre.simplified();
        if (resultat.montant_present) { resultat.confiance = SaisieAnalysee::Confiance::partielle; }
        return resultat;
    }
    const QString normalise = normaliser_pour_recherche(libre);
    const QRegularExpression revenu = expression(QStringLiteral("(?<![\\p{L}])(salaire|revenu|prime|remboursement)(?![\\p{L}])"));
    if (revenu.match(normalise).hasMatch()) { resultat.type = TypeTransaction::revenu; }
    QSet<int> correspondances;
    QMap<int, QStringList> termes_par_categorie;
    QMap<int, QString> noms;
    for (const Categorie &categorie : categories) {
        if (categorie.id <= 0 || categorie.nom.trimmed().isEmpty()) { continue; }
        const QString nom = normaliser_pour_recherche(categorie.nom);
        QStringList termes; termes << nom;
        if (nom == QLatin1String("transport")) { termes << QStringLiteral("taxi") << QStringLiteral("bus"); }
        if (nom == QLatin1String("alimentation")) { termes << QStringLiteral("courses"); }
        for (const QString &terme : termes) {
            const QRegularExpression mot = expression(QStringLiteral("(?<![\\p{L}\\p{N}])%1(?![\\p{L}\\p{N}])").arg(QRegularExpression::escape(terme)));
            if (mot.match(normalise).hasMatch()) { correspondances.insert(categorie.id); noms.insert(categorie.id, categorie.nom); termes_par_categorie[categorie.id] << terme; }
        }
    }
    if (correspondances.size() == 1) {
        resultat.categorie_id = *correspondances.constBegin(); resultat.categorie_nom = noms.value(resultat.categorie_id);
        // Masquer les mots reconnus sans perdre l'orthographe des autres mots.
        auto mots = expression(QStringLiteral("[\\p{L}\\p{N}]+(?:[\\p{L}\\p{M}\\p{N}]+)*")).globalMatch(libre);
        while (mots.hasNext()) {
            const auto m = mots.next();
            if (termes_par_categorie.value(resultat.categorie_id).contains(normaliser_pour_recherche(m.captured()))) {
                masquer(libre, m.capturedStart(), m.capturedLength());
            }
        }
        resultat.messages << QObject::tr("Catégorie probable : %1 ; vérifiez et modifiez si nécessaire.").arg(resultat.categorie_nom);
    } else if (correspondances.size() > 1) { resultat.messages << QObject::tr("Plusieurs catégories possibles : choisissez-en une."); }
    else { resultat.messages << QObject::tr("Catégorie non reconnue : choisissez-en une."); }
    resultat.mots_restants = libre.simplified();
    if (resultat.montant_present) {
        resultat.confiance = (resultat.date.isValid() && resultat.categorie_id > 0)
            ? SaisieAnalysee::Confiance::probable : SaisieAnalysee::Confiance::partielle;
    }
    return resultat;
}
