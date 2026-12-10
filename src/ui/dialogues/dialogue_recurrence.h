#ifndef DIALOGUE_RECURRENCE_H
#define DIALOGUE_RECURRENCE_H

#include <QDialog>
#include "core/modele/recurrence.h"

class QCheckBox; class QComboBox; class QDateEdit; class QLineEdit; class QSpinBox;
class ServiceCompte; class ServiceCategorie;

class DialogueRecurrence : public QDialog
{
    Q_OBJECT
public:
    DialogueRecurrence(ServiceCompte *comptes, ServiceCategorie *categories,
                       const Recurrence &initiale = Recurrence(), QWidget *parent = nullptr);
    Recurrence recurrence() const;
private slots:
    void changer_periode(int index);
private:
    QLineEdit *m_nom = nullptr;
    QComboBox *m_type = nullptr;
    QLineEdit *m_montant = nullptr;
    QComboBox *m_compte = nullptr;
    QComboBox *m_categorie = nullptr;
    QComboBox *m_periode = nullptr;
    QSpinBox *m_jour_mois = nullptr;
    QComboBox *m_jour_semaine = nullptr;
    QDateEdit *m_debut = nullptr;
    QCheckBox *m_sans_fin = nullptr;
    QDateEdit *m_fin = nullptr;
    QLineEdit *m_note = nullptr;
};

#endif // DIALOGUE_RECURRENCE_H
