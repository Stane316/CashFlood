// Dialogue de premier lancement S09, enrichi en Qt Widgets pour S20.
#ifndef DIALOGUE_ACCUEIL_H
#define DIALOGUE_ACCUEIL_H
#include <QDialog>
#include <QScrollArea>
#include <QVector>
#include "core/services/plan_demo.h"
#include "core/services/service_parametres.h"
namespace Ui { class DialogueAccueil; }
class QLabel;
class QFrame;
class QKeyEvent;
class QEvent;
class QPushButton;
class QStackedWidget;
class QBoxLayout;
class QCheckBox;
class QGraphicsOpacityEffect;
class QPropertyAnimation;
class QResizeEvent;
class QShowEvent;
// Cartes Qt natives indépendantes ; navigation et sélection accessibles au clavier.
class ListeProfilsAnimee : public QScrollArea
{
    Q_OBJECT
public:
    explicit ListeProfilsAnimee(QWidget *parent = nullptr);
    int count() const { return m_cartes.size(); }
    int currentRow() const { return m_courant; }
    QPushButton *carte(int index) const;
    void setCurrentRow(int index);
    void definir_reduction(bool reduire);
    void demarrer_apparition();
    void appliquer_theme();
signals:
    void currentRowChanged(int index);
    void activated();
protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
private:
    void deplacer_selection(bool animer);
    QWidget *m_contenu = nullptr;
    QFrame *m_indicateur = nullptr;
    QPropertyAnimation *m_glissement = nullptr;
    QVector<QPushButton *> m_cartes;
    int m_courant = -1;
    bool m_reduire = false;
};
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
    ListeProfilsAnimee *m_choix = nullptr;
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
