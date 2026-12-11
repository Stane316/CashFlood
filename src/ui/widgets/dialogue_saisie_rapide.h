// ----------------------------------------------------------------------------
// dialogue_saisie_rapide.h
// Rôle : Déclaration de la boîte de saisie rapide
// ----------------------------------------------------------------------------
#ifndef DIALOGUE_SAISIE_RAPIDE_H
#define DIALOGUE_SAISIE_RAPIDE_H
#include <QDialog>
class QLineEdit;
class DialogueSaisieRapide : public QDialog
{
public:
    explicit DialogueSaisieRapide(QWidget *parent = nullptr);
    QString phrase() const;
private:
    QLineEdit *m_phrase;
};
#endif
