// Dialogue de premier lancement S09, enrichi en Qt Widgets pour S20.
#ifndef DIALOGUE_ACCUEIL_H
#define DIALOGUE_ACCUEIL_H
#include <QDialog>
#include "core/services/plan_demo.h"
#include "core/services/service_parametres.h"
namespace Ui { class DialogueAccueil; }
class QLabel;
class QListWidget;
class QPushButton;
class QStackedWidget;
class QBoxLayout;
class QCheckBox;
class QGraphicsOpacityEffect;
class QPropertyAnimation;
class QResizeEvent;
class QShowEvent;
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
protected:
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
private:
    void construire_parcours();
    void choisir(int index);
    void appliquer_theme();
    void aller_reglages();
    void revenir_choix();
    Ui::DialogueAccueil *m_ui;
    QListWidget *m_choix = nullptr;
    QLabel *m_detail = nullptr;
    QLabel *m_resume = nullptr;
    QStackedWidget *m_etapes = nullptr;
    QBoxLayout *m_liste_et_detail = nullptr;
    QPushButton *m_suivant = nullptr;
    QPushButton *m_retour = nullptr;
    QCheckBox *m_animation_active = nullptr;
    QGraphicsOpacityEffect *m_opacite = nullptr;
    QPropertyAnimation *m_animation = nullptr;
    bool m_premiere_apparition = true;
};
#endif
