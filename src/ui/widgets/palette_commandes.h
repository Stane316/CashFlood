// Rôle : dialogue de recherche et de sélection des commandes S11.
// Module : S11   Auteur : équipe Ca$hfl00d
#ifndef PALETTE_COMMANDES_H
#define PALETTE_COMMANDES_H
#include <QDialog>
#include "catalogue_commandes.h"
class QLineEdit;
class QListWidget;
class QLabel;
class PaletteCommandes : public QDialog
{
    Q_OBJECT
public:
    explicit PaletteCommandes(QWidget *parent = nullptr);
    void definir_commandes(const QList<CommandePalette> &commandes);
    void ouvrir();
signals:
    void commande_choisie(const QString &id);
protected:
    bool eventFilter(QObject *objet, QEvent *evenement) override;
private:
    void filtrer();
    void deplacer(int sens);
    void executer();
    QList<CommandePalette> m_commandes;
    QLineEdit *m_recherche;
    QListWidget *m_liste;
    QLabel *m_vide;
};
#endif
