// qualite:ignore NOM-05 le fichier regroupe deux retours visibles, aucune classe « Retours »
// ----------------------------------------------------------------------------
// retours.h
// Role : les retours visibles de l'application (lot U-4 du chantier M8-U).
//        C5 MessageAction : « c'est fait », discret, en bas de page.
//        C6 EtatVide      : ce qu'on montre quand il n'y a encore rien.
// Module : M8-U, lot U-4   Auteur : Stane   Date : 03/12/2026
// Remarque : un retour d'action n'est pas une boite modale. L'utilisateur ne
//            doit jamais avoir a cliquer sur « OK » pour continuer a travailler :
//            le message apparait, puis s'efface seul (3 s).
// ----------------------------------------------------------------------------
#ifndef RETOURS_H
#define RETOURS_H

#include <QFrame>
#include <QWidget>

#include "ui/icones.h"

class QLabel;
class QPushButton;
class QGraphicsOpacityEffect;
class QPropertyAnimation;
class QTimer;

// C5 — confirmation discrete d'une action reussie (ou avertissement, ou echec).
class MessageAction : public QFrame
{
    Q_OBJECT

public:
    enum class Type
    {
        Succes,
        Avertissement,
        Erreur
    };

    explicit MessageAction(QWidget *parent = nullptr);

    // Affiche le message et programme son effacement.
    void afficher(const QString &texte, Type type = Type::Succes);
    void masquer();

private:
    QLabel *m_icone = nullptr;
    QLabel *m_texte = nullptr;
    QGraphicsOpacityEffect *m_opacite = nullptr;
    QPropertyAnimation *m_animation = nullptr;
    QTimer *m_minuteur = nullptr;
};

// C6 — etat vide : une icone, un titre, une explication, et l'action a faire.
//      Un ecran vide n'est pas une impasse : c'est une invitation.
class EtatVide : public QWidget
{
    Q_OBJECT

public:
    EtatVide(const QString &titre,
             const QString &explication,
             const QString &action,
             Icones::Nom icone = Icones::Nom::Vide,
             QWidget *parent = nullptr);

    QPushButton *bouton_action() const { return m_bouton; }

signals:
    void action_demandee();

private:
    QPushButton *m_bouton = nullptr;
};

#endif // RETOURS_H
