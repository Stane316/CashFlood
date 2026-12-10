// ----------------------------------------------------------------------------
// importateur_csv.h
// Rôle : valider l'aperçu et coordonner l'import CSV par les services métier.
// S14 — aucune instruction SQL directe dans ce module.
// ----------------------------------------------------------------------------
#ifndef IMPORTATEUR_CSV_H
#define IMPORTATEUR_CSV_H

#include <QByteArray>
#include <QList>
#include <QString>
#include <QVector>

#include "core/modele/resultat.h"
#include "core/modele/transaction.h"

class ServiceCategorie;
class ServiceCompte;
class ServiceTransaction;

namespace ImportCsv
{
struct LigneImport
{
    int numero = 0;
    Transaction transaction;
    QString cle_doublon;
};

struct RejetImport
{
    int numero = 0;
    QString motif;
};

struct ApercuImport
{
    int nombre_enregistrements = 0;
    QVector<LigneImport> valides;
    QList<RejetImport> rejets;
    int doublons_potentiels = 0;
    QString erreur_fatale;

    bool peut_importer() const { return erreur_fatale.isEmpty() && !valides.isEmpty(); }
};

enum class PolitiqueDoublons
{
    conserver,
    ignorer_correspondances_exactes
};

class ImportateurCsv
{
public:
    ImportateurCsv(ServiceTransaction *transactions, ServiceCompte *comptes,
                   ServiceCategorie *categories);

    // Parse, résout les noms, valide avec le service de transactions, et prépare les compteurs.
    // Aucun changement de base n'est fait par cette méthode.
    ApercuImport previsualiser(const QByteArray &octets) const;

    // L'appel doit suivre la confirmation de l'aperçu. Les insertions sont déléguées à
    // ServiceTransaction::ajouter_lot(), qui valide et commit/rollback un lot atomique.
    Resultat importer(const ApercuImport &apercu, PolitiqueDoublons politique);
    Resultat commencer_import(const ApercuImport &apercu, PolitiqueDoublons politique);
    Resultat continuer_import(int maximum_par_etape, bool *termine);
    Resultat annuler_import();

private:
    ServiceTransaction *m_transactions;
    ServiceCompte *m_comptes;
    ServiceCategorie *m_categories;
    bool m_import_en_cours = false;
};
} // namespace ImportCsv

#endif // IMPORTATEUR_CSV_H
