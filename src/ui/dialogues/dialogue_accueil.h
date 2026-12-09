// ----------------------------------------------------------------------------
// dialogue_accueil.h
// Rôle : implémentation et vérification du sprint S09.
// Module : S09   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
#ifndef DIALOGUE_ACCUEIL_H
#define DIALOGUE_ACCUEIL_H
#include <QDialog>
#include "core/services/plan_demo.h"
#include "core/services/service_parametres.h"
namespace Ui { class DialogueAccueil; }
class DialogueAccueil : public QDialog
{
    Q_OBJECT
public:
    enum Parcours { Passer = 0, Creer = 1, Exemple = 2 };
    explicit DialogueAccueil(ServiceParametres *parametres, QWidget *parent = nullptr);
    ~DialogueAccueil() override;
    int jour() const;
    ServiceParametres::PreferenceTheme preference() const;
    PlanDemo::Profil profil() const;
private:
    Ui::DialogueAccueil *m_ui;
};
#endif
