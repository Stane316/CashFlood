// Rôle : construire et filtrer le catalogue sans effectuer de geste utilisateur.
// Module : S11   Auteur : équipe Ca$hfl00d
#include "catalogue_commandes.h"
#include "core/texte_recherche.h"
#include <QObject>

QList<CommandePalette> CatalogueCommandes::construire()
{
    QList<CommandePalette> commandes;
    const auto ajouter = [&commandes](const char *id, const QString &nom, const QStringList &mots, Icones::Nom icone) {
        CommandePalette c; c.id = QString::fromLatin1(id); c.libelle = nom; c.mots_cles = mots; c.icone = icone;
        commandes.append(c);
    };
    ajouter("tableau", QObject::tr("Tableau de bord"), {QObject::tr("accueil chiffres analyses")}, Icones::Nom::TableauDeBord);
    ajouter("comptes", QObject::tr("Comptes"), {QObject::tr("banque solde")}, Icones::Nom::Comptes);
    ajouter("transactions", QObject::tr("Transactions"), {QObject::tr("opérations dépenses revenus")}, Icones::Nom::Transactions);
    ajouter("budgets", QObject::tr("Budgets"), {QObject::tr("plafonds")}, Icones::Nom::Budgets);
    ajouter("categories", QObject::tr("Catégories"), {QObject::tr("postes")}, Icones::Nom::Categories);
    ajouter("reglages", QObject::tr("Réglages"), {QObject::tr("paramètres préférences")}, Icones::Nom::Reglages);
    ajouter("nouvelle_transaction", QObject::tr("Nouvelle transaction"), {QObject::tr("ajouter opération dépense revenu")}, Icones::Nom::Ajouter);
    ajouter("supprimer_transaction", QObject::tr("Supprimer la transaction sélectionnée"), {QObject::tr("effacer opération")}, Icones::Nom::Supprimer);
    ajouter("nouveau", QObject::tr("Nouveau sur la page"), {QObject::tr("ajouter créer")}, Icones::Nom::Ajouter);
    ajouter("supprimer", QObject::tr("Supprimer la sélection"), {QObject::tr("effacer")}, Icones::Nom::Supprimer);
    ajouter("rafraichir", QObject::tr("Rafraîchir la page"), {QObject::tr("actualiser")}, Icones::Nom::Reinitialiser);
    ajouter("filtres", QObject::tr("Effacer les filtres"), {QObject::tr("réinitialiser recherche")}, Icones::Nom::Filtres);
    ajouter("sauvegarder", QObject::tr("Sauvegarder la base"), {QObject::tr("copie sauvegarde")}, Icones::Nom::Enregistrer);
    ajouter("exporter", QObject::tr("Exporter les opérations affichées"), {QObject::tr("csv transactions")}, Icones::Nom::Exporter);
    ajouter("reinitialiser", QObject::tr("Réinitialiser les données"), {QObject::tr("effacer base")}, Icones::Nom::Reinitialiser);
    ajouter("quitter", QObject::tr("Quitter"), {QObject::tr("fermer application")}, Icones::Nom::Fermer);
    ajouter("exemple", QObject::tr("Charger un exemple"), {QObject::tr("démonstration profil")}, Icones::Nom::Ouvrir);
    ajouter("propos", QObject::tr("À propos"), {QObject::tr("aide informations")}, Icones::Nom::Info);
    ajouter("theme", QObject::tr("Basculer le thème"), {QObject::tr("sombre clair apparence")}, Icones::Nom::Soleil);
    return commandes;
}
QList<CommandePalette> CatalogueCommandes::filtrer(const QList<CommandePalette> &commandes, const QString &texte)
{
    const QStringList mots = mots_de_recherche(texte);
    QList<CommandePalette> resultats;
    for (const CommandePalette &commande : commandes) {
        const QString comparable = normaliser_pour_recherche(commande.libelle + QLatin1Char(' ') + commande.mots_cles.join(QLatin1Char(' ')));
        bool correspond = true;
        for (const QString &mot : mots) { if (!comparable.contains(mot)) { correspond = false; break; } }
        if (correspond) { resultats.append(commande); }
    }
    return resultats;
}
