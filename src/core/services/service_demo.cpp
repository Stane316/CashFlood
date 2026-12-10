// ----------------------------------------------------------------------------
// service_demo.cpp
// Rôle : implémentation et vérification du sprint S09.
// Module : S09   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
// S09 : seuls les services existants créent les données ; aucun SQL d'insertion ici.
#include "service_demo.h"
#include <QSignalBlocker>
#include <QStringList>
#include "core/donnees/gestionnaire_base.h"
#include "core/modele/filtre_transactions.h"
#include "core/services/service_compte.h"
#include "core/services/service_categorie.h"
#include "core/services/service_transaction.h"
#include "core/services/service_budget.h"
#include "core/services/service_etiquette.h"
#include "core/services/service_parametres.h"
#include "core/texte.h"

ServiceDemo::ServiceDemo(GestionnaireBase *base, ServiceCompte *comptes,
                         ServiceCategorie *categories, ServiceTransaction *transactions,
                         ServiceBudget *budgets, ServiceEtiquette *etiquettes, ServiceParametres *parametres, QObject *parent)
    : QObject(parent), m_base(base), m_comptes(comptes), m_categories(categories),
      m_transactions(transactions), m_budgets(budgets), m_etiquettes(etiquettes), m_parametres(parametres) {}

bool ServiceDemo::contient_donnees_financieres() const
{
    return m_comptes && m_transactions && m_budgets &&
        (!m_comptes->lister().isEmpty() || !m_transactions->rechercher(FiltreTransactions()).isEmpty()
         || !m_budgets->lister().isEmpty());
}

Resultat ServiceDemo::charger(PlanDemo::Profil profil, const QDate &date, quint32 graine,
                              bool ajout_confirme, Bilan *bilan, int jour_debut)
{
    if (bilan) {
        *bilan = Bilan();
    }
    if (!m_base || !m_comptes || !m_categories || !m_transactions || !m_budgets || !m_etiquettes || !m_parametres) {
        return Resultat::erreur(tr("Le service de démonstration n'est pas disponible."));
    }
    if (contient_donnees_financieres() && !ajout_confirme) {
        return Resultat::erreur(tr("La base contient déjà des données. Confirmez explicitement l'ajout."));
    }
    const int debut = jour_debut == 0 ? m_parametres->jour_debut_mois() : jour_debut;
    const PlanDemo::Jeu plan = PlanDemo::creer(profil, date, graine, debut);
    if (plan.operations.isEmpty()) {
        return Resultat::erreur(tr("Profil ou date de démonstration invalide."));
    }
    if (!m_base->commencer_lot()) {
        return Resultat::erreur(tr("Impossible de démarrer le chargement."));
    }
    Bilan cree;
    Resultat resultat = Resultat::ok();
    {
        // Les abonnés ne voient pas d'état intermédiaire ni d'alertes sur 90 écritures.
        QSignalBlocker c(m_comptes), k(m_categories), t(m_transactions), b(m_budgets), e(m_etiquettes), p(m_parametres);
        const QStringList noms_categories = QStringList() << QStringLiteral("Alimentation")
            << QStringLiteral("Transport") << QStringLiteral("Loisirs") << QStringLiteral("Revenus")
            << QStringLiteral("Logement") << QStringLiteral("Santé") << QStringLiteral("Éducation")
            << QStringLiteral("Communication") << QStringLiteral("Divers") << QStringLiteral("Épargne");
        QList<int> categories;
        for (const QString &nom : noms_categories) {
            int id = 0;
            const QList<Categorie> existantes = m_categories->lister();
            for (const Categorie &cat : existantes) {
                if (Texte::egales_sans_casse_ni_accents(cat.nom, nom)) {
                    id = cat.id;
                    break;
                }
            }
            if (!id) {
                resultat = m_categories->creer(nom);
                if (!resultat.est_succes()) {
                    break;
                }
                id = int(resultat.id_cree()); ++cree.categories_creees;
            }
            categories.append(id);
        }
        cree.categories_utilisees = categories.size();
        QList<int> comptes;
        if (resultat.est_succes()) {
            const QStringList noms = QStringList() << QStringLiteral("Exemple — compte courant")
                                                   << QStringLiteral("Exemple — mobile money");
            for (const QString &nom : noms) {
                resultat = m_comptes->creer(nom, 500000);
                if (!resultat.est_succes()) {
                    break;
                }
                comptes.append(int(resultat.id_cree())); ++cree.comptes;
            }
        }
        QList<int> etiquettes;
        if (resultat.est_succes()) {
            const QStringList noms = QStringList() << QStringLiteral("Exemple maison")
                << QStringLiteral("Exemple travail") << QStringLiteral("Exemple famille")
                << QStringLiteral("Exemple sortie");
            for (const QString &nom : noms) {
                resultat = m_etiquettes->creer(nom);
                if (!resultat.est_succes()) {
                    break;
                }
                etiquettes.append(int(resultat.id_cree())); ++cree.etiquettes;
            }
        }
        if (resultat.est_succes()) {
            const QStringList noms = QStringList() << QStringLiteral("Exemple alimentation")
                << QStringLiteral("Exemple transport") << QStringLiteral("Exemple loisirs");
            // Le profil épargnant garde des plafonds confortables : son taux reste sous
            // le seuil d'alerte de 80 %, tandis que les deux autres partagent les plafonds.
            const qint64 plafonds_standard[] = {105000, 78000, 78000};
            const qint64 plafonds_epargnant[] = {135000, 100000, 100000};
            for (int i = 0; i < 3; ++i) {
                const qint64 plafond = (profil == PlanDemo::Profil::Epargnant || profil == PlanDemo::Profil::EpargneIntensive)
                                           ? plafonds_epargnant[i] : plafonds_standard[i];
                resultat = m_budgets->creer(noms[i], plafond, QList<int>() << categories[i]);
                if (!resultat.est_succes()) {
                    break;
                }
                ++cree.budgets;
            }
        }
        if (resultat.est_succes()) {
            for (const PlanDemo::Operation &op : plan.operations) {
                Transaction transaction;
                transaction.compte_id = comptes[op.compte];
                transaction.categorie_id = categories[op.categorie];
                transaction.type = op.type;
                transaction.montant = op.montant;
                transaction.date_operation = op.date;
                transaction.description = op.description;
                resultat = m_transactions->ajouter(transaction);
                if (!resultat.est_succes()) {
                    break;
                }
                resultat = m_etiquettes->affecter(int(resultat.id_cree()), QList<int>() << etiquettes[op.etiquette]);
                if (!resultat.est_succes()) {
                    break;
                }
                ++cree.transactions;
                if (op.type == TypeTransaction::revenu) {
                    cree.revenus += op.montant;
                }
                else cree.depenses += op.montant;
            }
        }
        if (resultat.est_succes()) {
            QString libelle;
            switch (profil) {
            case PlanDemo::Profil::Equilibre: libelle = QStringLiteral("équilibré"); break;
            case PlanDemo::Profil::Depensier: libelle = QStringLiteral("dépensier"); break;
            case PlanDemo::Profil::Epargnant: libelle = QStringLiteral("épargnant"); break;
            case PlanDemo::Profil::EpargneIntensive: libelle = QStringLiteral("épargne intensive"); break;
            }
            resultat = m_parametres->definir_profil_demo(libelle);
            if (resultat.est_succes()) {
                resultat = m_parametres->definir_comptes_demo(
                    QStringLiteral("%1,%2").arg(comptes[0]).arg(comptes[1]));
            }
        }
        if (!resultat.est_succes()) {
            if (!m_base->annuler_lot()) {
                return Resultat::erreur(tr("Échec du chargement et de son annulation : vérifiez la base et votre sauvegarde."));
            }
            return resultat;
        }
        if (!m_base->valider_lot()) {
            if (!m_base->annuler_lot()) {
                return Resultat::erreur(tr("Échec de validation et d'annulation : vérifiez la base et votre sauvegarde."));
            }
            return Resultat::erreur(tr("Impossible de valider l'exemple ; le lot a été annulé."));
        }
    }
    if (bilan) {
        *bilan = cree;
    }
    emit m_comptes->comptes_modifies();
    emit m_categories->categories_modifiees();
    emit m_transactions->transactions_modifiees();
    emit m_budgets->budgets_modifies();
    emit m_etiquettes->etiquettes_modifiees();
    emit m_parametres->parametres_modifies();
    emit exemple_charge();
    return Resultat::ok();
}
