// ----------------------------------------------------------------------------
// modele_transactions.cpp
// Role : implementation de modele_transactions.h.
// Module : M4 (transactions), etape U2 de la fiche   Auteur : Stane   Date : 03/12/2026
// ----------------------------------------------------------------------------
#include "modele_transactions.h"

#include <QColor>
#include <QFont>

#include "core/formatage_montant.h"
#include "ui/composants.h"
#include "ui/theme.h"

namespace
{
// Le montant affiche porte son signe : c'est le TYPE qui le donne, la donnee reste
// toujours positive (RM-T1, decision D-05).
QString montant_affiche(const Transaction &transaction)
{
    const bool depense = transaction.type == TypeTransaction::depense;
    return (depense ? QStringLiteral("- ") : QStringLiteral("+ "))
           + formater_montant(transaction.montant);
}
}

ModeleTransactions::ModeleTransactions(QObject *parent)
    : QAbstractTableModel(parent)
{
}

void ModeleTransactions::mettre_en_evidence_jour(const QDate &date)
{
    m_jour_mis_en_evidence = date;
    if (!m_transactions.isEmpty())
        emit dataChanged(index(0,0), index(m_transactions.size()-1, NombreColonnes-1), QVector<int>() << Qt::BackgroundRole);
}

// Un modele de TABLEAU : avec un parent valide, il n'y a rien a afficher. Sans cette
// regle, une QTableView invente des lignes fantomes (piege 6 de la fiche M4).
int ModeleTransactions::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_transactions.size();
}

int ModeleTransactions::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : NombreColonnes;
}

QVariant ModeleTransactions::data(const QModelIndex &index, int role) const
{
    // piege 7 : data() est appelee avant tout affichage, parfois avec un index invalide.
    if (!index.isValid() || index.row() < 0 || index.row() >= m_transactions.size()) {
        return QVariant();
    }

    const Transaction &transaction = m_transactions.at(index.row());
    const bool depense = transaction.type == TypeTransaction::depense;

    if (role == Qt::BackgroundRole && m_jour_mis_en_evidence.isValid()
            && transaction.date_operation == m_jour_mis_en_evidence)
        return QColor(Theme::selection());

    switch (role) {
    case Qt::DisplayRole:
        switch (index.column()) {
        case ColonneDate:
            // Une date illisible ne doit pas faire un trou : on l'ecrit.
            return transaction.date_operation.isValid()
                       ? transaction.date_operation.toString(QStringLiteral("dd/MM/yyyy"))
                       : tr("date inconnue");
        case ColonneDescription: {
            const QString texte = transaction.description.isEmpty() ? tr("(sans description)")
                                                                    : transaction.description;
            return transaction.recurrence_id > 0 ? texte + QStringLiteral("  ↻") : texte;
        }
        case ColonneCategorie:
            return nom_categorie(transaction.categorie_id);
        case ColonneEtiquettes: {
            // Le texte nu, sans le diese : c'est la forme que lit un lecteur d'ecran et que
            // compare un test. Le dessin (puces, #, « +2 ») est le travail du delegue.
            const QStringList noms = noms_etiquettes(transaction);
            return noms.isEmpty() ? QString() : noms.join(QStringLiteral(", "));
        }
        case ColonneCompte:
            return nom_compte(transaction.compte_id);
        case ColonneMontant:
            return montant_affiche(transaction);
        default:
            return QVariant();
        }

    case Qt::UserRole:
        // LA valeur de tri. Sans elle, « 12 000 » passerait avant « 900 » (piege 1) :
        // on trie sur la valeur, jamais sur le texte affiche.
        switch (index.column()) {
        case ColonneDate:
            return transaction.date_operation;
        case ColonneMontant:
            return depense ? -transaction.montant : transaction.montant;
        case ColonneDescription:
            return transaction.description;
        case ColonneCategorie:
            return nom_categorie(transaction.categorie_id);
        case ColonneEtiquettes:
            return noms_etiquettes(transaction).join(QStringLiteral(", "));
        case ColonneCompte:
            return nom_compte(transaction.compte_id);
        default:
            return QVariant();
        }

    case RoleEtiquettesNoms:
        return noms_etiquettes(transaction);

    case RoleEtiquettesCouleurs:
        return couleurs_etiquettes(transaction);

    case Qt::DecorationRole:
        // BO-3 (CO-9, CO-10) : la colonne Categorie porte la pastille. Aucune colonne
        // ajoutee, donc aucune largeur perdue a 960x600.
        if (index.column() == ColonneCategorie) {
            return Composants::pastille_categorie(couleur_categorie(transaction.categorie_id));
        }
        return QVariant();

    case Qt::ForegroundRole:
        // La couleur ne sert qu'au montant : ailleurs, elle distrairait.
        if (index.column() == ColonneMontant) {
            return QColor(depense ? Theme::negatif() : Theme::positif());
        }
        return QVariant();

    case Qt::TextAlignmentRole:
        if (index.column() == ColonneMontant) {
            return int(Qt::AlignRight | Qt::AlignVCenter);
        }
        return int(Qt::AlignLeft | Qt::AlignVCenter);

    case Qt::FontRole:
        if (index.column() == ColonneMontant) {
            QFont police;
            police.setWeight(QFont::DemiBold);
            return police;
        }
        return QVariant();

    case Qt::ToolTipRole:
        if (transaction.recurrence_id > 0 && m_noms_recurrences.contains(transaction.recurrence_id)) {
            return tr("Récurrence : %1").arg(m_noms_recurrences.value(transaction.recurrence_id));
        }
        // La ligne entiere se lit ici, y compris ce que la colonne ne montre pas.
        // Sprint 08 : l'infobulle de la colonne Etiquettes donne les noms COMPLETS, y compris
        // ceux que le « +2 » cache. C'est la contrepartie du repli : rien n'est perdu.
        if (index.column() == ColonneEtiquettes) {
            const QStringList noms = noms_etiquettes(transaction);
            return noms.isEmpty() ? tr("Aucune étiquette")
                                  : noms.join(QStringLiteral(" · "));
        }
        return tr("%1 — %2 — %3 — %4")
            .arg(transaction.date_operation.toString(QStringLiteral("dd/MM/yyyy")),
                 transaction.description.isEmpty() ? tr("(sans description)")
                                                  : transaction.description,
                 nom_categorie(transaction.categorie_id),
                 montant_affiche(transaction));

    default:
        return QVariant();
    }
}

QVariant ModeleTransactions::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return QVariant();
    }

    switch (section) {
    case ColonneDate:
        return tr("Date");
    case ColonneDescription:
        return tr("Description");
    case ColonneCategorie:
        return tr("Catégorie");
    case ColonneEtiquettes:
        return tr("Étiquettes");
    case ColonneCompte:
        return tr("Compte");
    case ColonneMontant:
        return tr("Montant");
    default:
        return QVariant();
    }
}

void ModeleTransactions::definir_transactions(const QList<Transaction> &transactions)
{
    beginResetModel();
    m_transactions = transactions;
    endResetModel();
}

void ModeleTransactions::definir_noms_comptes(const QHash<int, QString> &noms)
{
    beginResetModel();
    m_noms_comptes = noms;
    endResetModel();
}

void ModeleTransactions::definir_noms_categories(const QHash<int, QString> &noms)
{
    beginResetModel();
    m_noms_categories = noms;
    endResetModel();
}

void ModeleTransactions::definir_couleurs_categories(const QHash<int, QString> &couleurs)
{
    beginResetModel();
    m_couleurs_categories = couleurs;
    endResetModel();
}

void ModeleTransactions::definir_etiquettes_des_transactions(
    const QHash<int, QList<int> > &etiquettes)
{
    beginResetModel();
    m_etiquettes_des_transactions = etiquettes;
    endResetModel();
}

void ModeleTransactions::definir_noms_recurrences(const QHash<int, QString> &noms)
{
    beginResetModel();
    m_noms_recurrences = noms;
    endResetModel();
}

void ModeleTransactions::definir_etiquettes(const QList<Etiquette> &etiquettes)
{
    beginResetModel();
    m_etiquettes.clear();
    for (const Etiquette &etiquette : etiquettes) {
        m_etiquettes.insert(etiquette.id, etiquette);
    }
    endResetModel();
}

QStringList ModeleTransactions::noms_etiquettes(const Transaction &transaction) const
{
    QStringList noms;
    // Les identifiants viennent de la transaction (relue par le depot) : c'est la seule
    // source juste apres un enregistrement, la table de la page pouvant avoir une seconde
    // de retard.
    for (int id : transaction.etiquettes_ids) {
        const Etiquette etiquette = m_etiquettes.value(id);
        if (etiquette.id != 0) {
            noms.append(etiquette.nom);
        }
        else {
            // Etiquette supprimee entre la lecture et l'affichage : on ne peint pas une puce
            // sans nom, et on ne fait pas disparaitre l'information en silence.
            noms.append(tr("(étiquette supprimée)"));
        }
    }
    return noms;
}

QStringList ModeleTransactions::couleurs_etiquettes(const Transaction &transaction) const
{
    QStringList couleurs;
    for (int id : transaction.etiquettes_ids) {
        const Etiquette etiquette = m_etiquettes.value(id);
        // Meme longueur que noms_etiquettes(), TOUJOURS : c'est ce qui garantit que la puce 2
        // prend la couleur de la puce 2.
        couleurs.append(etiquette.id != 0 ? etiquette.couleur : QString());
    }
    return couleurs;
}

Transaction ModeleTransactions::transaction_a(int ligne) const
{
    if (ligne < 0 || ligne >= m_transactions.size()) {
        return Transaction();
    }
    return m_transactions.at(ligne);
}

const QList<Transaction> &ModeleTransactions::transactions() const
{
    return m_transactions;
}

// Un identifiant inconnu donne « (inconnu) » : la fiche M4 le demande explicitement,
// plutot qu'une case vide ou un plantage.
QString ModeleTransactions::nom_compte(int identifiant) const
{
    return m_noms_comptes.value(identifiant, tr("(inconnu)"));
}

QString ModeleTransactions::nom_categorie(int identifiant) const
{
    return m_noms_categories.value(identifiant, tr("(inconnu)"));
}

QString ModeleTransactions::couleur_categorie(int identifiant) const
{
    // Aucune table, ou categorie inconnue : chaine vide, donc pastille cerclée et vide.
    return m_couleurs_categories.value(identifiant, QString());
}
