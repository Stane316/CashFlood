// ----------------------------------------------------------------------------
// recurrence.h — modèle et calculs calendaires purs de S15 (BO-5).
// ----------------------------------------------------------------------------
#ifndef RECURRENCE_H
#define RECURRENCE_H

#include <QDate>
#include <QList>
#include <QString>
#include "core/modele/type_transaction.h"

enum class PeriodeRecurrence { Mensuelle, Hebdomadaire };

struct Recurrence
{
    int id = 0;
    QString nom;
    TypeTransaction type = TypeTransaction::depense;
    qint64 montant_cents = 0;
    int compte_id = 0;
    int categorie_id = 0;
    PeriodeRecurrence periode = PeriodeRecurrence::Mensuelle;
    int jour_du_mois = 1;       // 1..31 pour mensuel
    int jour_de_semaine = 1;    // QDate::dayOfWeek(): lundi=1..dimanche=7
    QDate date_debut;
    QDate date_fin;             // invalide = sans fin, sinon inclusive
    bool actif = true;
    QDate derniere_generation;  // curseur idempotent, indépendant de la présence de la transaction
    QString note;
};

namespace CalculRecurrence {
QDate premiere_echeance(const Recurrence &recurrence);
QDate echeance_suivante(const Recurrence &recurrence, const QDate &echeance_courante);
QList<QDate> echeances_jusqua(const Recurrence &recurrence, const QDate &borne_inclusive,
                              const QDate &strictement_apres = QDate());
QDate prochaine_echeance(const Recurrence &recurrence, const QDate &a_partir_du);
int compter_echeances(const Recurrence &recurrence, const QDate &borne_inclusive,
                      const QDate &strictement_apres = QDate());
}

#endif // RECURRENCE_H
