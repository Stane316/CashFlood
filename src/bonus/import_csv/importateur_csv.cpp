// ----------------------------------------------------------------------------
// importateur_csv.cpp
// S14 — validation CSV et délégation d'écriture aux services du cœur.
// ----------------------------------------------------------------------------
#include "importateur_csv.h"

#include <QDate>
#include <QHash>
#include <QSet>

#include "core/modele/categorie.h"
#include "core/modele/compte.h"
#include "core/modele/filtre_transactions.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "core/services/service_transaction.h"
#include "parseur_csv.h"

namespace
{
QString cle_nom(const QString &nom)
{
    return nom.trimmed().normalized(QString::NormalizationForm_C).toCaseFolded();
}

QString cle_transaction(const Transaction &t)
{
    return QString::number(t.date_operation.toJulianDay()) + QLatin1Char('|')
           + QString::number(static_cast<int>(t.type)) + QLatin1Char('|')
           + QString::number(t.categorie_id) + QLatin1Char('|')
           + QString::number(t.compte_id) + QLatin1Char('|')
           + QString::number(t.montant) + QLatin1Char('|') + t.description.trimmed();
}

int resoudre(const QHash<QString, QList<int>> &index, const QString &nom, bool *ambigu)
{
    const QList<int> ids = index.value(cle_nom(nom));
    *ambigu = ids.size() > 1;
    return ids.size() == 1 ? ids.first() : 0;
}

bool entier_positif_strict(const QString &texte, qint64 *valeur)
{
    if (texte.isEmpty()) {
        return false;
    }
    for (QChar c : texte) {
        if (c < QLatin1Char('0') || c > QLatin1Char('9')) {
            return false;
        }
    }
    bool ok = false;
    const qint64 nombre = texte.toLongLong(&ok, 10);
    if (!ok || nombre <= 0 || nombre > Q_INT64_C(1000000000000)) {
        return false;
    }
    *valeur = nombre;
    return true;
}

void indexer_transactions(const QList<Transaction> &transactions, QSet<QString> *cles)
{
    for (const Transaction &transaction : transactions) {
        cles->insert(cle_transaction(transaction));
    }
}
}

ImportCsv::ImportateurCsv::ImportateurCsv(ServiceTransaction *transactions, ServiceCompte *comptes,
                                          ServiceCategorie *categories)
    : m_transactions(transactions)
    , m_comptes(comptes)
    , m_categories(categories)
{
}

ImportCsv::ApercuImport ImportCsv::ImportateurCsv::previsualiser(const QByteArray &octets) const
{
    ApercuImport apercu;
    const ResultatAnalyse analyse = analyser(octets);
    if (!analyse.est_complet) {
        apercu.erreur_fatale = analyse.erreurs.isEmpty()
                                   ? QStringLiteral("Le fichier CSV n’a pas pu être analysé.")
                                   : analyse.erreurs.first().message;
        return apercu;
    }
    if (m_transactions == nullptr || m_comptes == nullptr || m_categories == nullptr) {
        apercu.erreur_fatale = QStringLiteral("Les services nécessaires à l’import ne sont pas initialisés.");
        return apercu;
    }

    apercu.nombre_enregistrements = qMax(0, analyse.enregistrements.size() - 1);
    QHash<int, QString> erreurs_structurelles;
    for (const ErreurAnalyse &erreur : analyse.erreurs) {
        erreurs_structurelles.insert(erreur.numero, erreur.message);
    }

    QHash<QString, QList<int>> index_comptes;
    QHash<QString, QList<int>> index_categories;
    const QList<Compte> comptes = m_comptes->lister();
    const QList<Categorie> categories = m_categories->lister();
    for (const Compte &compte : comptes) {
        index_comptes[cle_nom(compte.nom)].append(compte.id);
    }
    for (const Categorie &categorie : categories) {
        index_categories[cle_nom(categorie.nom)].append(categorie.id);
    }

    QSet<QString> deja_vus;
    QSet<QString> deja_en_import;
    indexer_transactions(m_transactions->rechercher(FiltreTransactions()), &deja_vus);

    for (int i = 1; i < analyse.enregistrements.size(); ++i) {
        const Enregistrement &ligne = analyse.enregistrements.at(i);
        RejetImport rejet;
        rejet.numero = ligne.numero;
        if (erreurs_structurelles.contains(ligne.numero)) {
            rejet.motif = erreurs_structurelles.value(ligne.numero);
            apercu.rejets.append(rejet);
            continue;
        }

        const QStringList &f = ligne.champs;
        const QString date_texte = f.at(0).trimmed();
        const QDate date = QDate::fromString(date_texte, Qt::ISODate);
        if (!date.isValid() || date.toString(Qt::ISODate) != date_texte) {
            rejet.motif = QStringLiteral("La date doit être une date ISO réelle (AAAA-MM-JJ).");
            apercu.rejets.append(rejet);
            continue;
        }

        Transaction transaction;
        transaction.date_operation = date;
        const QString type = f.at(1).trimmed();
        if (type.compare(QStringLiteral("Revenu"), Qt::CaseInsensitive) == 0) {
            transaction.type = TypeTransaction::revenu;
        } else if (type.compare(QStringLiteral("Dépense"), Qt::CaseInsensitive) == 0) {
            transaction.type = TypeTransaction::depense;
        } else {
            rejet.motif = QStringLiteral("Le type doit être « Revenu » ou « Dépense ».");
            apercu.rejets.append(rejet);
            continue;
        }

        bool ambigu_compte = false;
        transaction.compte_id = resoudre(index_comptes, f.at(3), &ambigu_compte);
        if (ambigu_compte) {
            rejet.motif = QStringLiteral("Le nom du compte correspond à plusieurs comptes.");
            apercu.rejets.append(rejet);
            continue;
        }
        if (transaction.compte_id == 0) {
            rejet.motif = QStringLiteral("Compte inconnu : créez-le avant l’import.");
            apercu.rejets.append(rejet);
            continue;
        }

        bool ambigu_categorie = false;
        transaction.categorie_id = resoudre(index_categories, f.at(2), &ambigu_categorie);
        if (ambigu_categorie) {
            rejet.motif = QStringLiteral("Le nom de la catégorie correspond à plusieurs catégories.");
            apercu.rejets.append(rejet);
            continue;
        }
        if (transaction.categorie_id == 0) {
            rejet.motif = QStringLiteral("Catégorie inconnue : créez-la avant l’import.");
            apercu.rejets.append(rejet);
            continue;
        }

        if (!entier_positif_strict(f.at(4).trimmed(), &transaction.montant)) {
            rejet.motif = QStringLiteral("Le montant doit être un entier positif en FCFA.");
            apercu.rejets.append(rejet);
            continue;
        }
        transaction.description = f.at(5);
        if (transaction.description.trimmed().size() > 200) {
            rejet.motif = QStringLiteral("La description dépasse la limite de 200 caractères.");
            apercu.rejets.append(rejet);
            continue;
        }

        const Resultat validation = m_transactions->valider_pour_import(transaction);
        if (!validation.est_succes()) {
            rejet.motif = validation.message();
            apercu.rejets.append(rejet);
            continue;
        }

        LigneImport candidate;
        candidate.numero = ligne.numero;
        candidate.transaction = transaction;
        candidate.cle_doublon = cle_transaction(transaction);
        if (deja_vus.contains(candidate.cle_doublon)
            || deja_en_import.contains(candidate.cle_doublon)) {
            ++apercu.doublons_potentiels;
        }
        deja_en_import.insert(candidate.cle_doublon);
        apercu.valides.append(candidate);
    }
    return apercu;
}

Resultat ImportCsv::ImportateurCsv::commencer_import(const ApercuImport &apercu,
                                                     PolitiqueDoublons politique)
{
    if (apercu.erreur_fatale.size() > 0) {
        return Resultat::erreur(apercu.erreur_fatale);
    }
    if (m_transactions == nullptr) {
        return Resultat::erreur(QStringLiteral("Le service des transactions n’est pas initialisé."));
    }

    QList<Transaction> selection;
    selection.reserve(apercu.valides.size());
    QSet<QString> existants;
    if (politique == PolitiqueDoublons::ignorer_correspondances_exactes) {
        indexer_transactions(m_transactions->rechercher(FiltreTransactions()), &existants);
    }
    QSet<QString> deja_ajoutes;
    for (const LigneImport &ligne : apercu.valides) {
        if (politique == PolitiqueDoublons::ignorer_correspondances_exactes
            && (existants.contains(ligne.cle_doublon) || deja_ajoutes.contains(ligne.cle_doublon))) {
            continue;
        }
        selection.append(ligne.transaction);
        deja_ajoutes.insert(ligne.cle_doublon);
    }
    if (selection.isEmpty()) {
        m_import_en_cours = false;
        return Resultat::ok(0);
    }
    const Resultat resultat = m_transactions->commencer_import_lot(selection);
    m_import_en_cours = resultat.est_succes();
    return resultat;
}

Resultat ImportCsv::ImportateurCsv::continuer_import(int maximum_par_etape, bool *termine)
{
    if (!m_import_en_cours || m_transactions == nullptr) {
        if (termine != nullptr) {
            *termine = true;
        }
        return Resultat::erreur(QStringLiteral("Aucun import CSV n’est en cours."));
    }
    const Resultat resultat = m_transactions->continuer_import_lot(maximum_par_etape, termine);
    if (!resultat.est_succes() || (termine != nullptr && *termine)) {
        m_import_en_cours = false;
    }
    return resultat;
}

Resultat ImportCsv::ImportateurCsv::annuler_import()
{
    if (!m_import_en_cours || m_transactions == nullptr) {
        return Resultat::erreur(QStringLiteral("Aucun import CSV n’est en cours."));
    }
    const Resultat resultat = m_transactions->annuler_import_lot();
    m_import_en_cours = false;
    return resultat;
}

Resultat ImportCsv::ImportateurCsv::importer(const ApercuImport &apercu,
                                              PolitiqueDoublons politique)
{
    const Resultat depart = commencer_import(apercu, politique);
    if (!depart.est_succes() || !m_import_en_cours) {
        return depart;
    }
    bool termine = false;
    Resultat dernier = Resultat::ok();
    do {
        dernier = continuer_import(apercu.valides.size(), &termine);
    } while (dernier.est_succes() && !termine);
    return dernier;
}
