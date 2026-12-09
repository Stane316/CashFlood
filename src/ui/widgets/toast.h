// ----------------------------------------------------------------------------
// toast.h
// Rôle    : les notifications ephemeres du sprint 07 (N-6) : un toast, et la pile qui les
//           empile en bas a droite de la zone de contenu.
// Module  : M8-U (socle visuel)   Exigences : N-6 · criteres de sortie du sprint 07
// Auteur  : Stane            Date : 11/12/2026
// Remarque: un toast INFORME, il ne bloque jamais. Il ne prend pas le focus, il ne se place
//           pas devant une saisie, et il s'efface seul. Le seul geste qu'il offre est
//           « Annuler », et seulement quand l'action est reversible.
// ----------------------------------------------------------------------------
#ifndef TOAST_H
#define TOAST_H

#include <QFrame>
#include <QList>
#include <QString>

class QLabel;
class QPushButton;
class QHBoxLayout;
class QVBoxLayout;
class QGraphicsOpacityEffect;
class QPropertyAnimation;
class QTimer;

// Une notification : une icone, un mot ecrit, un texte, et parfois « Annuler ».
class Toast : public QFrame
{
    Q_OBJECT

public:
    // Les quatre variantes du produit. Chacune porte un MOT ecrit, pas seulement une
    // couleur : « Enregistre », « Attention »... Un daltonien doit pouvoir lire le toast.
    enum class Type
    {
        succes,
        info,
        avertissement,
        erreur
    };

    enum
    {
        // 4 s : une confirmation de succes. 6 s : une action encore annulable (suppression).
        // Mesures demandees par la fiche : 4 s (+/- 0,5) et 6 s pour la suppression.
        DUREE_STANDARD = 4000,
        DUREE_ANNULABLE = 6000,
        LARGEUR_MAX = 340
    };

    explicit Toast(QWidget *parent = nullptr);

    // Affiche (ou rafraichit) le toast. Une duree de 0 garde la duree standard.
    void afficher(const QString &texte, Type type, const QString &action = QString(),
                  int duree_en_ms = DUREE_STANDARD);

    // Fait disparaitre le toast maintenant (bouton, minuterie, fin de vie de la pile).
    void expirer();

    // Ce que l'utilisateur lit, et ce que les tests verifient.
    QString texte() const;
    QString mot() const;
    Type type() const { return m_type; }
    bool a_action() const;
    bool est_termine() const { return m_a_signale; }
    QPushButton *bouton_action() const { return m_action; }

signals:
    // Emis quand l'utilisateur clique « Annuler ». La pile ne fait rien de ce signal :
    // c'est l'appelant qui sait quoi annuler.
    void action_demandee();
    // Emis UNE fois, quand le toast a fini sa vie (minuterie, clic, ou fermeture).
    void termine(Toast *toast);

private:
    // Construit les widgets enfants : le cadre, l'icone, les deux etiquettes et le bouton.
    // Separee du constructeur pour que celui-ci reste court et lisible.
    void construire_interface();
    // Pose l'icone et les deux etiquettes dans la disposition horizontale du toast.
    void ajouter_le_contenu(QHBoxLayout *disposition);
    // Applique le mot, l'icone et la variante de style d'un type de notification.
    void applique_style(Type type);
    void terminer();

    QLabel *m_icone = nullptr;
    QLabel *m_mot = nullptr;
    QLabel *m_texte = nullptr;
    QPushButton *m_action = nullptr;
    QGraphicsOpacityEffect *m_opacite = nullptr;
    QPropertyAnimation *m_animation = nullptr;
    QTimer *m_minuteur = nullptr;
    Type m_type = Type::succes;
    bool m_est_termine = false;   // la disparition est engagee
    bool m_a_signale = false;     // termine() a deja ete emis
};

// La pile : au plus trois toasts visibles, les suivants attendent leur tour. Elle vit dans
// la zone de contenu (jamais devant le dock ni la barre d'etat) et ne prend pas le focus.
class PileToasts : public QWidget
{
    Q_OBJECT

public:
    enum
    {
        VISIBLES_MAX = 3,
        MARGE = 24
    };

    explicit PileToasts(QWidget *parent = nullptr);

    // Rend le toast cree (ou rafraichi). L'appelant peut connecter action_demandee.
    Toast *notifier(const QString &texte, Toast::Type type, const QString &action = QString(),
                    int duree_en_ms = Toast::DUREE_STANDARD);

    int nombre_visibles() const { return m_visibles.size(); }
    int nombre_en_attente() const { return m_attente.size(); }
    QList<Toast *> toasts_visibles() const { return m_visibles; }

    // Place la pile en bas a droite de son parent. Appelee a chaque changement et a chaque
    // redimensionnement du parent (filtre d'evenement).
    void repositionner();

    // Ferme tous les toasts, visibles et en attente.
    void vider();

protected:
    bool eventFilter(QObject *objet, QEvent *evenement) override;

private:
    // Une notification qui attend son tour : on garde la DEMANDE, pas un widget invisible.
    // Un toast en attente n'existe donc pas encore a l'ecran, et ne peut pas etre clique.
    struct Demande
    {
        QString texte;
        Toast::Type type = Toast::Type::succes;
        QString action;
        int duree = Toast::DUREE_STANDARD;
    };

    Toast *creer(const Demande &demande);
    void retirer(Toast *toast);
    void promouvoir();

    QVBoxLayout *m_disposition = nullptr;
    QList<Toast *> m_visibles;
    QList<Demande> m_attente;
    bool m_est_placement_en_cours = false;
};

#endif // TOAST_H
