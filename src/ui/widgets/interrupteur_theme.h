// ----------------------------------------------------------------------------
// interrupteur_theme.h
// Rôle    : l'interrupteur animé clair / sombre de l'en-tête (correctif 11, 10/12/2026).
// Module  : UI / widgets (M8-U)   Auteur : Stane   Date : 10/12/2026
//
// From Uiverse.io by JkHuger - https://uiverse.io/JkHuger/itchy-turtle-45
// MIT License, Copyright (c) JkHuger (JkHuger)
//
// POURQUOI CE FICHIER
//   Le sprint BO-4 avait rangé la bascule de thème dans le menu « Affichage ». C'est une
//   cachette : personne ne va chercher un réglage d'affichage dans un menu pour découvrir
//   que le logiciel a un mode sombre. Stane a demandé l'interrupteur du composant Uiverse
//   qu'il avait repéré, EN HAUT À DROITE de la fenêtre, « avec le soleil et la lune ».
//
//   Le composant d'origine est du HTML/CSS : une case à cocher `input.switch` de 130 x 50,
//   une pastille blanche de 46 px qui glisse de 80 px en s'étirant à 75 px à mi-course, et
//   un astre de 15 px — soleil doré en mode clair, croissant de lune blanc en mode sombre —
//   qui tourne de 170° autour d'un point fixe pendant que la pastille voyage.
//
//   Ce fichier en est la transposition en QWidget : aucune feuille de style, aucune
//   animation CSS. Tout est peint au QPainter et animé par QPropertyAnimation, mais les
//   NOMBRES sont ceux du composant : 130, 50, 25, 2, 46, 80, 75, 700 ms, 170°, les six
//   teintes de la palette « interrupteur » (Theme::interrupteur()). Les images de
//   PREUVES/ ont été obtenues en rendant le CSS d'origine dans un navigateur puis en
//   comparant pixel à pixel : l'écart mesuré est dans RAPPORT_VALIDATION.md.
//
// CE QUE LE COMPOSANT NE FAIT PAS
//   Il ne change pas le thème lui-même : il DIT ce que l'utilisateur veut (`mode_demande`),
//   et c'est FenetrePrincipale::basculer_theme() qui applique et enregistre — un seul
//   chemin pour un changement de thème, que le geste vienne de l'interrupteur, du menu ou
//   du raccourci Ctrl+Maj+T.
// ----------------------------------------------------------------------------
#ifndef INTERRUPTEUR_THEME_H
#define INTERRUPTEUR_THEME_H

#include <QAbstractButton>
#include <QSize>

class QPropertyAnimation;

// L'interrupteur clair / sombre. Coché = clair (« le jour »), décoché = sombre : c'est la
// convention du composant d'origine (`:checked` = piste cyan + soleil), et elle se lit
// sans légende — pastille à droite et soleil, ou pastille à gauche et lune.
class InterrupteurTheme : public QAbstractButton
{
    Q_OBJECT
    // 0 = départ de l'animation, 1 = arrivée. Pilotée par une QPropertyAnimation linéaire :
    // toutes les courbes du composant (la glissade, l'étirement, la rotation) sont
    // appliquées ici, dans la peinture, exactement comme le navigateur le fait.
    Q_PROPERTY(qreal avancement READ avancement WRITE set_avancement)

public:
    // Géométrie du composant d'origine, en pixels CSS. Rien n'est écrit ailleurs.
    enum Mesures : int
    {
        LARGEUR = 130,      // width
        HAUTEUR = 50,       // height
        RAYON = 25,         // border-radius
        MARGE = 2,          // left / top de la pastille
        PASTILLE = 46,      // width / height de la pastille
        COURSE = 80,        // translateX(0 -> 80px)  ==  LARGEUR - 2*MARGE - PASTILLE
        ETIREMENT = 75,     // width à 50 % de l'animation
        ASTRE = 15,         // width / height du soleil et de la lune
        DUREE_MS = 700      // animation: .7s
    };

    explicit InterrupteurTheme(QWidget *parent = nullptr);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

    // L'état visé (ou atteint) : vrai = thème sombre.
    bool est_sombre() const;
    qreal avancement() const;

    // Le mode à afficher SANS animation et SANS émettre `mode_demande` : c'est la fenêtre
    // qui l'appelle après un changement de thème venu d'ailleurs (menu, raccourci, base au
    // démarrage). Sans effet si l'état est déjà le bon — sans quoi le changement de thème
    // provoqué par l'interrupteur lui-même couperait sa propre animation (thème appliqué
    // -> theme_change -> retour ici).
    void set_sombre(bool sombre);

public slots:
    // Le geste : on inverse l'état, on lance l'animation, on annonce le mode voulu.
    void basculer();
    void set_avancement(qreal valeur);

signals:
    void mode_demande(bool sombre);

protected:
    void paintEvent(QPaintEvent *evenement) override;
    // Espace et Entrée : QAbstractButton les transforme déjà en `clicked`, que la fenêtre
    // relie à basculer(). On ne traite ici que ce que Qt ne fait pas : rien d'autre.

private:
    // Les quatre courbes du composant, recopiées telles quelles :
    //   glissade et étirement : cubic-bezier(.8, .5, .2, 1.4)   (dépasse 1 : c'est le rebond)
    //   rotation et apparition de l'astre : ease  =  cubic-bezier(.25, .1, .25, 1)
    // La première est évaluée en résolvant x(t) par Newton, comme le fait le navigateur.
    static qreal bezier(qreal avancement, qreal x1, qreal y1, qreal x2, qreal y2);

    // La largeur de la pastille à l'instant u : 46 px aux deux bouts, 75 px à mi-course,
    // avec la courbe ci-dessus appliquée à CHAQUE moitié (les deux images-clés du CSS).
    static qreal largeur_pastille(qreal u);
    // La part de soleil (1) ou de lune (0) : le CSS ne change d'astre que dans les 10 %
    // du dernier dixième de l'animation (images-clés 90 % et 100 %).
    static qreal solarite(qreal u);

    void annoncer_etat();
    void rafraichir_bulle();

    // L'état visé commande TOUTE la peinture (position de la pastille, teinte de la piste,
    // astre, ombre intérieure) : il n'existe pas de second drapeau qui pourrait le
    // contredire — c'est exactement le défaut que le dock vient de payer (correctif 11).
    bool m_sombre = false;          // état visé / atteint
    bool m_anime = false;           // une animation tourne
    qreal m_avancement = 1.0;       // 1 = arrivé
    QPropertyAnimation *m_animation = nullptr;
};

#endif // INTERRUPTEUR_THEME_H
