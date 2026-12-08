// ----------------------------------------------------------------------------
// export_csv.cpp
// Rôle    : implementation de export_csv.h (BO-2, S10).
// Module  : BO-2 (export CSV), src/bonus/   Auteur : Stane   Date : 08/12/2026
// ----------------------------------------------------------------------------
#include "export_csv.h"

// Les includes du coeur passent par INCLUDEPATH += $$PWD/../../.. (voir export_csv.pri) :
// un bonus lit le coeur comme n'importe quelle couche, il ne remonte jamais par un chemin
// relatif du type ../../core/...

#include <QDate>
#include <QFile>
#include <QSaveFile>
#include <QStringList>
#include <QTextStream>


namespace
{
// Le BOM UTF-8, écrit TROIS octets en tête de fichier. Sans lui, Excel en français devine
// l'encodage du systeme et « Épargne » s'ouvre en « Ã‰pargne ». C'est le seul octet du fichier
// qui ne soit pas du texte.
const char BOM_UTF8[] = "\xEF\xBB\xBF";

QString type_en_francais(TypeTransaction type)
{
    return (type == TypeTransaction::revenu) ? QStringLiteral("Revenu")
                                             : QStringLiteral("Dépense");
}
} // namespace

QString ExportCsv::en_tete()
{
    return QStringLiteral("Date;Type;Catégorie;Compte;Montant;Description");
}

QString ExportCsv::proteger(const QString &champ)
{
    // RFC 4180 : guillemets autour du champ s'il contient le separateur, un guillemet, un
    // retour a la ligne... et guillemets DOUBLES a l'interieur. Sans cela, une description
    // comme « Pain ; lait » decalerait toutes les colonnes de la ligne.
    const bool a_proteger = champ.contains(QLatin1Char(';')) || champ.contains(QLatin1Char('"'))
                            || champ.contains(QLatin1Char('\n')) || champ.contains(QLatin1Char('\r'));
    if (!a_proteger) {
        return champ;
    }
    QString protege = champ;
    protege.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QLatin1Char('"') + protege + QLatin1Char('"');
}

QString ExportCsv::ligne(const Transaction &transaction, const QString &nom_du_compte,
                         const QString &nom_de_la_categorie)
{
    QStringList champs;
    // Date ISO : 2026-12-07. Une date invalide s'ecrit vide plutot que 0000-00-00.
    champs << (transaction.date_operation.isValid()
                   ? transaction.date_operation.toString(Qt::ISODate)
                   : QString());
    champs << type_en_francais(transaction.type);
    champs << nom_de_la_categorie;
    champs << nom_du_compte;
    // Le montant est deja un entier de FCFA (RT-02) : aucun formatage, aucun separateur de
    // milliers, aucun suffixe. C'est la valeur que le tableur doit pouvoir additionner.
    champs << QString::number(transaction.montant);
    champs << transaction.description;

    QStringList proteges;
    proteges.reserve(champs.size());
    for (const QString &champ : champs) {
        proteges << proteger(champ);
    }
    return proteges.join(QLatin1Char(';'));
}

QString ExportCsv::en_texte(const QList<Transaction> &transactions,
                            const QHash<int, QString> &noms_des_comptes,
                            const QHash<int, QString> &noms_des_categories)
{
    // PAS de BOM ici : QString n'est pas un fichier, et Qt retire le BOM a la lecture
    // (QString::fromUtf8 le supprime). Le BOM est pose par ecrire(), juste avant les octets.
    QString texte = en_tete();
    texte += QLatin1Char('\n');
    for (const Transaction &transaction : transactions) {
        texte += ligne(transaction, noms_des_comptes.value(transaction.compte_id),
                       noms_des_categories.value(transaction.categorie_id));
        texte += QLatin1Char('\n');
    }
    return texte;
}

Resultat ExportCsv::ecrire(const QList<Transaction> &transactions, const QString &chemin,
                           const QHash<int, QString> &noms_des_comptes,
                           const QHash<int, QString> &noms_des_categories)
{
    if (chemin.trimmed().isEmpty()) {
        return Resultat::erreur(QStringLiteral("Aucun fichier de destination n'a été choisi."));
    }
    if (transactions.isEmpty()) {
        // Un fichier a en-tete seule laisserait croire que l'export a reussi : on le refuse,
        // et le message dit quoi faire (retirer les filtres).
        return Resultat::erreur(QStringLiteral(
            "Il n'y a aucune opération à exporter : retirez les filtres, puis réessayez."));
    }

    // QSaveFile : le fichier n'apparait qu'une fois completement ecrit. Un export interrompu
    // ne laisse jamais un fichier a moitie rempli sous le bon nom (meme regle que la sauvegarde
    // de la base, RM-D1).
    QSaveFile fichier(chemin);
    if (!fichier.open(QIODevice::WriteOnly)) {
        return Resultat::erreur(QStringLiteral("Impossible d'écrire dans ce dossier : %1")
                                    .arg(fichier.errorString()));
    }

    // Le BOM part en octets bruts, le reste en UTF-8 : QTextStream avec le codec UTF-8
    // n'ecrirait pas de BOM.
    const QByteArray octets =
        QByteArray(BOM_UTF8) + en_texte(transactions, noms_des_comptes, noms_des_categories).toUtf8();

    if (fichier.write(octets) != octets.size()) {
        fichier.cancelWriting();
        return Resultat::erreur(QStringLiteral("L'écriture du fichier a échoué (disque plein ?)."));
    }
    if (!fichier.commit()) {
        return Resultat::erreur(QStringLiteral("Le fichier n'a pas pu être enregistré : %1")
                                    .arg(fichier.errorString()));
    }
    return Resultat::ok(static_cast<qint64>(transactions.size()));
}
