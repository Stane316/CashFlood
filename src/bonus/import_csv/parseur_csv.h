// ----------------------------------------------------------------------------
// parseur_csv.h
// Rôle : parser le dialecte CSV produit par CashFlood, sans accès SQL ni interface.
// S14 — BO-2. C++11 / QtCore ; aucune dépendance externe.
// ----------------------------------------------------------------------------
#ifndef PARSEUR_CSV_H
#define PARSEUR_CSV_H

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVector>

namespace ImportCsv
{
struct Enregistrement
{
    Enregistrement() : numero(0) {}
    int numero;                 // numéro logique d'enregistrement, en-tête compris
    QStringList champs;
};

struct ErreurAnalyse
{
    ErreurAnalyse() : numero(0) {}
    ErreurAnalyse(int numero_ligne, const QString &description)
        : numero(numero_ligne), message(description) {}
    int numero;
    QString message;
};

struct ResultatAnalyse
{
    QVector<Enregistrement> enregistrements;
    QList<ErreurAnalyse> erreurs;
    bool est_complet = false; // parsing entier et en-tête valides ; les erreurs de lignes restent rapportées
    bool est_valide = false;
};

// Analyse strictement le CSV CashFlood : UTF-8 (BOM initial facultatif), séparateur ';',
// guillemets doubles RFC 4180, CRLF/LF. Les octets invalides et structures mal formées sont
// refusés ; aucune conversion de caractères de remplacement n'est faite silencieusement.
ResultatAnalyse analyser(const QByteArray &octets);

// En-tête produit par ExportCsv::en_tete(), exposé pour garder un seul contrat de colonnes.
QStringList en_tete_attendue();
} // namespace ImportCsv

#endif // PARSEUR_CSV_H
