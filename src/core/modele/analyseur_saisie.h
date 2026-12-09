// Rôle : interprétation pure d'une phrase courte, sans accès aux données.
// Module : S12 (N-5)   Auteur : équipe Ca$hfl00d
#ifndef ANALYSEUR_SAISIE_H
#define ANALYSEUR_SAISIE_H
#include <QDate>
#include <QList>
#include <QString>
#include <QStringList>
#include "categorie.h"
#include "type_transaction.h"
struct SaisieAnalysee
{
    qint64 montant = 0;
    bool montant_present = false;
    QDate date;
    bool date_mentionnee = false;
    TypeTransaction type = TypeTransaction::depense;
    int categorie_id = 0;
    QString categorie_nom;
    QString mots_restants;
    QStringList messages;
    QStringList montants_detectes;
    QStringList dates_detectees;
    enum class Confiance { aucune, partielle, probable };
    Confiance confiance = Confiance::aucune;
    bool texte_trop_long = false;
};
class AnalyseurSaisie
{
public:
    static SaisieAnalysee analyser(const QString &phrase, const QList<Categorie> &categories,
                                  const QDate &reference);
};
#endif
