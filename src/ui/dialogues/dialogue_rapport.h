#ifndef DIALOGUE_RAPPORT_H
#define DIALOGUE_RAPPORT_H

#include <QDialog>
#include <QDate>

class QDateEdit;
class QLabel;
class ServiceBudget;

class DialogueRapport : public QDialog
{
    Q_OBJECT
public:
    explicit DialogueRapport(ServiceBudget *budgets, QWidget *parent = nullptr);
    QDate date_reference() const;

private slots:
    void actualiser_periode(const QDate &date);

private:
    ServiceBudget *m_budgets;
    QDateEdit *m_mois = nullptr;
    QLabel *m_periode = nullptr;
    int m_jour_debut = 1;
};

#endif // DIALOGUE_RAPPORT_H
