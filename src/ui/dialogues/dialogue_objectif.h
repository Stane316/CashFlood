#ifndef DIALOGUE_OBJECTIF_H
#define DIALOGUE_OBJECTIF_H

#include <QDialog>
#include "core/modele/objectif_epargne.h"

class QComboBox;
class QDateEdit;
class QLineEdit;
class QCheckBox;
class QLabel;
class ServiceEpargne;
class ServiceTransaction;

class DialogueObjectif : public QDialog
{
    Q_OBJECT
public:
    DialogueObjectif(ServiceEpargne *service, ServiceTransaction *transactions,
                     QWidget *parent = nullptr);
    DialogueObjectif(ServiceEpargne *service, ServiceTransaction *transactions,
                     const ObjectifEpargne &objectif, QWidget *parent = nullptr);
    void accept() override;

private:
    void construire(const ObjectifEpargne *objectif);
    void charger_transactions();
    int transaction_selectionnee() const;
    ServiceEpargne *m_service;
    ServiceTransaction *m_transactions;
    ObjectifEpargne m_objectif;
    bool m_modification = false;
    QLineEdit *m_nom = nullptr;
    QLineEdit *m_cible = nullptr;
    QCheckBox *m_a_echeance = nullptr;
    QDateEdit *m_echeance = nullptr;
    QLineEdit *m_note = nullptr;
    QLineEdit *m_premier_versement = nullptr;
    QDateEdit *m_date_premier = nullptr;
    QLineEdit *m_note_premier = nullptr;
    QComboBox *m_transaction = nullptr;
    QLabel *m_erreur = nullptr;
};

#endif // DIALOGUE_OBJECTIF_H
