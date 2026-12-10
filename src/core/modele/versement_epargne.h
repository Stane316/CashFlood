// Modèle pur d'un versement explicite à un objectif d'épargne (S13, N-8).
#ifndef VERSEMENT_EPARGNE_H
#define VERSEMENT_EPARGNE_H

#include <QDate>
#include <QString>

struct VersementEpargne
{
    int id = 0;
    int objectif_id = 0;
    qint64 montant_cents = 0;
    QDate date;
    QString note;
    // Référence déclarative facultative : ne modifie pas la transaction et ne certifie pas
    // qu'elle représente un transfert. 0 signifie « aucune transaction liée ».
    int transaction_id = 0;
};

#endif // VERSEMENT_EPARGNE_H
