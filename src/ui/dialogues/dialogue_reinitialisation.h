// ----------------------------------------------------------------------------
// dialogue_reinitialisation.h
// Role : la fenetre de remise a zero : une seule fenetre, deux etapes. 1) l'utilisateur voit ce
//        qui sera efface et choisit (ou refuse) une sauvegarde ; 2) il tape EFFACER pour
//        debloquer le bouton rouge. Etapes U1 et U2 de la fiche M7.
// Module : M7 (reinitialisation et sauvegarde), etage U   Auteur : Stane   Date : 05/12/2026
// Remarque : elle ne connait QUE le service. Elle n'ecrit jamais dans la base elle-meme (RT-01),
//            et elle ne decide pas de la regle de securite : si la sauvegarde echoue, c'est le
//            service qui refuse, et la fenetre reste ouverte avec le message du service.
// ----------------------------------------------------------------------------
#ifndef DIALOGUE_REINITIALISATION_H
#define DIALOGUE_REINITIALISATION_H

#include <QDialog>
#include <QString>

class ServiceDonnees;

namespace Ui { class DialogueReinitialisation; }

class DialogueReinitialisation : public QDialog
{
    Q_OBJECT

public:
    explicit DialogueReinitialisation(ServiceDonnees *service, QWidget *parent = nullptr);
    ~DialogueReinitialisation() override;

    // Le mot a taper. Une seule definition, utilisee par l'affichage ET par la verification :
    // changer le mot ne peut pas desynchroniser les deux.
    static QString mot_confirmation();

    // Memorise l'emplacement de la sauvegarde. Appelee par « Parcourir… » ; publique pour que
    // les essais n'aient pas a ouvrir une boite de dialogue systeme (elle attendrait un clic).
    void definir_destination(const QString &chemin);

    // Appelee par le bouton rouge. Si le service refuse, la fenetre RESTE ouverte et affiche la
    // raison : rien n'a ete efface et l'utilisateur garde sa saisie.
    void accept() override;

private slots:
    void parcourir();
    void effacer_sans_sauvegarde();
    void rafraichir_etat();

private:
    // Vrai quand les deux etapes sont franchies : mot correct ET (sauvegarde choisie OU refusee).
    bool peut_effacer() const;

    Ui::DialogueReinitialisation *m_ui;
    ServiceDonnees *m_service;
    QString m_destination;
};

#endif // DIALOGUE_REINITIALISATION_H
