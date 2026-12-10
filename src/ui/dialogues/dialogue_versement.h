#ifndef DIALOGUE_VERSEMENT_H
#define DIALOGUE_VERSEMENT_H

#include <QDialog>

class QComboBox;
class QDateEdit;
class QLineEdit;
class QLabel;
class ServiceEpargne;
class ServiceTransaction;

class DialogueVersement : public QDialog
{
    Q_OBJECT
public:
    DialogueVersement(ServiceEpargne *service, ServiceTransaction *transactions,
                      int objectif_id, const QString &nom_objectif, QWidget *parent = nullptr);
    void accept() override;
private:
    void charger_transactions();
    ServiceEpargne *m_service;
    ServiceTransaction *m_transactions;
    int m_objectif_id;
    QLineEdit *m_montant = nullptr;
    QDateEdit *m_date = nullptr;
    QLineEdit *m_note = nullptr;
    QComboBox *m_transaction = nullptr;
    QLabel *m_erreur = nullptr;
};

#endif // DIALOGUE_VERSEMENT_H
