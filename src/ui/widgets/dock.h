// ----------------------------------------------------------------------------
// dock.h
// Role : le dock de navigation — portage Qt du composant <Dock /> de React Bits
//        (TypeScript + Tailwind). Une barre qui grossit sous le pointeur, avec un ressort
//        par element, des tuiles rondes, une etiquette qui flotte, un point pour l'element
//        actif, des pastilles de notification et un menu contextuel.
// Module : M8-U, design I (lot S8a-v2)   Auteur : Stane   Date : 07/12/2026
// Remarque : ce fichier est la version Qt d'un composant web. Les noms des reglages sont ceux
//            des props d'origine (baseItemSize -> taille_base(), magnification ->
//            grossissement()...), pour qu'on puisse relire les deux cote a cote. Ce qui n'a
//            pas pu etre porte fidelement est ecrit dans docs/design/DOCK_NAVIGATION.md, avec
//            sa raison : rien n'est tu.
//
//            Le widget PEINT tout (panneau, tuiles, icones, pastilles, point). Les clics, le
//            focus et le clavier sont portes par de vrais QToolButton transparents poses
//            par-dessus : ils gardent le nom d'objet « boutonDestination », l'accessibilite
//            et le geste de la recette (le pilote clique un bouton par son texte).
// ----------------------------------------------------------------------------
#ifndef DOCK_H
#define DOCK_H

#include <QColor>
#include <QElapsedTimer>
#include <QIcon>
#include <QPointer>
#include <QString>
#include <QVector>
#include <QWidget>

#include <functional>
#include <vector>

class QButtonGroup;
class QPropertyAnimation;
class QTimer;
class QToolButton;

namespace Dock
{
// Une ligne de menu contextuel (l'equivalent de DockMenuItem du composant React).
struct LigneMenu
{
    QString libelle;
    QString raccourci;              // texte a droite, purement informatif
    bool separateur = false;        // cette ligne est un trait, pas un choix
    bool coche = false;             // affiche une coche
    bool coche_visible = false;     // la coche a un sens pour cette ligne
    bool actif = true;              // false : ligne grisee, non cliquable
    std::function<void()> geste;    // ce qui se passe au clic
    QVector<LigneMenu> sous_menu;   // non vide : sous-menu
};

// Un element du dock (l'equivalent de DockItemData).
struct Element
{
    QIcon icone;
    QString libelle;
    // CORRECTIF 11 (10/12) : plus de champ `actif` ici. Il y avait DEUX sources pour un
    // seul etat — ce champ, fige a la construction de la barre, et `m_actif`, pose par
    // set_element_actif() a chaque changement de page. Le dessin les additionnait :
    //     const bool actif = element.actif || (i == m_actif);
    // Resultat mesure le 10/12 : en theme sombre, « Tableau de bord » restait allume
    // quand on ouvrait « Budgets » — deux sections lumineuses dans le dock. Un seul
    // proprietaire desormais : set_element_actif(), et rien d'autre.
    QString pastille;               // vide : pas de pastille ; « true » : simple point
    bool pastille_point = false;
    QVector<LigneMenu> menu;        // menu contextuel (clic droit, touche Menu)
    bool separateur = false;        // cet « element » est un trait de separation
};

// Les reglages du ressort, en un seul objet : masse, raideur, amortissement.
struct Ressort
{
    double masse = 0.1;
    double raideur = 150.0;
    double amortissement = 12.0;
};
}  // namespace Dock

class DockNavigation : public QWidget
{
    Q_OBJECT

public:
    explicit DockNavigation(QWidget *parent = nullptr);
    ~DockNavigation() override;

    // --- Les elements -------------------------------------------------------
    void set_elements(const QVector<Dock::Element> &elements);
    int nombre_elements() const;
    void set_element_actif(int index);   // programme par le parent, ne declenche rien
    // Tel que le dessin le voit : l'element porte-t-il l'accent et son point ? Expose pour
    // que la recette et les tests puissent demander « combien d'elements sont marques ? »
    // sans refaire la peinture a la main (correctif 11).
    bool element_marque(int index) const;

    int element_actif() const;

    // --- Les reglages (props d'origine) -------------------------------------
    void set_taille_base(int px);          // baseItemSize
    void set_grossissement(int px);        // magnification
    void set_distance(int px);             // distance
    void set_hauteur_panneau(int px);      // panelHeight
    void set_ecart(int px);                // gap
    // Marge interieure du panneau, a gauche et a droite des tuiles. Le trait de separation
    // n'occupe qu'une fente de 2 px : c'est un trait, pas une tuile.
    void set_marge_interne(double px);
    void set_arrondi(double de_0_a_1);     // roundness
    void set_ressort(const Dock::Ressort &ressort);
    void set_rebond(bool actif);           // bounce
    void set_etiquettes(bool actives);     // showLabels
    void set_indicateurs(bool actifs);     // showIndicators
    void set_pastilles(bool actives);      // showBadges
    // Hauteur laissee entre le bas du panneau et le bas de la fenetre. Le dock ne doit pas
    // etre colle au bord : mesure du 07/12, il l'etait, et cela donnait l'impression d'une
    // barre d'etat plutot que d'un menu.
    void set_marge_bas(int px);
    void set_couleur_accent(const QColor &couleur);
    void set_couleur_pastille(const QColor &couleur);

    // Hauteur totale que le widget demande pour loger ses elements qui grandissent.
    int hauteur_totale() const;

    // Taille courante d'un element, en pixels. Sert a la mesure et aux tests : c'est la
    // seule facon de prouver que le grossissement a lieu sans lire une capture d'ecran.
    // Q_INVOKABLE : le banc de mesure (docs/design) est compile aussi contre develop, ou ce
    // composant n'existe pas ; il l'interroge donc par son nom, sans dependre du type.
    Q_INVOKABLE double taille_element(int index) const;
    // Le contenu de la pastille d'un element ("" s'il n'y en a pas). Sert a la mesure et a la
    // recette : prouver qu'un nombre est pose, et lequel.
    Q_INVOKABLE QString pastille(int index) const;

signals:
    void element_active(int index);          // clic sur un element (la page n'est pas changee ici)
    void survol_change(int index);           // -1 quand le pointeur quitte le dock

public slots:
    // BO-4 (10/12) : le dock CACHE deux teintes (l'accent et la couleur des pastilles) lues a
    // la construction. Sans ce rafraichissement, un changement de theme laissait le panneau
    // avec les couleurs de l'ancien mode. C'est un SLOT : le socle emet par SIGNAL/SLOT.
    void rafraichir_theme();

    // Rejoue le petit saut d'un element, comme un lancement d'application. Utilise au clic,
    // et disponible pour la recette (aucun effet de bord).
    void sauter(int index);

    // Met l'element `index` sous le feu des projecteurs, comme si le pointeur etait dessus :
    // il grossit, son etiquette s'affiche. Sert au banc de mesure (on ne pilote pas une
    // souris en mode offscreen) et, plus tard, a un raccourci clavier qui designe une
    // destination. -1 remet tout au repos.
    void survoler(int index);

    // L'etiquette est PEINTE dans le dock depuis le 07/12 (elle etait une fenetre separee, et
    // sur le poste de Stane elle ne s'affichait qu'apres un clic). Ces deux lectures servent au
    // banc de mesure, aux tests d'interface et a la recette.
    Q_INVOKABLE bool etiquette_visible() const;
    Q_INVOKABLE QString etiquette_texte() const;

protected:
    void paintEvent(QPaintEvent *evenement) override;
    void resizeEvent(QResizeEvent *evenement) override;
    void leaveEvent(QEvent *evenement) override;
    void mouseMoveEvent(QMouseEvent *evenement) override;
    bool eventFilter(QObject *objet, QEvent *evenement) override;

private slots:
    void avancer();          // un pas d'animation
    void clic_recu(int index);

private:
    struct Mouvement
    {
        double taille = 0.0;     // taille courante de la tuile
        double vitesse = 0.0;    // vitesse du ressort
        double montee = 0.0;     // hauteur du saut en cours
        double elan = 0.0;       // vitesse verticale du saut
        double gravite = 0.0;
        bool saute = false;
    };

    void reconstruire_zones();
    void maj_geometrie_zones();
    void demarrer_animation();
    void cibles(double *cible, double *centre_repos) const;

    void montrer_etiquette_bref(int index, int duree_ms);
    void peindre_etiquette(QPainter &peintre);
    int index_etiquette() const;      // la pastille a peindre, -1 s'il n'y en a pas
    double hauteur_etiquette() const; // hauteur de la pastille, pour la reserve de place
    void ouvrir_menu(int index, const QPoint &position_globale);
    QRectF rect_panneau() const;
    QRectF rect_element(int index, double taille, double montee) const;
    // La largeur d'une case : la taille de repos, sauf pour un trait de separation, qui
    // n'a pas de tuile et ne doit donc pas voler un emplacement de tuile.
    double largeur_element(int index) const;
    double largeur_contenu() const;     // cases + ecarts + marges interieures
    double x_element(int index) const;  // bord gauche d'une case, avant centrage

    QVector<Dock::Element> m_elements;
    QVector<QToolButton *> m_zones;
    QButtonGroup *m_groupe;
    QTimer *m_minuteur;
    QElapsedTimer m_chrono;


    Dock::Ressort m_ressort;
    int m_taille_base;
    int m_grossissement;
    int m_distance;
    int m_hauteur_panneau;
    int m_marge_bas;
    int m_ecart;
    double m_marge_interne;
    double m_arrondi;
    bool m_rebond;
    bool m_etiquettes;
    bool m_indicateurs;
    bool m_pastilles;
    QColor m_accent;
    QColor m_couleur_pastille;

    std::vector<Mouvement> m_mouvements;
    int m_actif;
    int m_survole;
    int m_etiquette_epinglee;   // etiquette affichee apres un clic, meme sans survol
    QTimer *m_minuteur_etiquette;
    bool m_pointeur_dedans;
    bool m_focus_clavier;   // le focus vient-il du clavier (et non du demarrage) ?
    double m_pointeur_x;
};

#endif  // DOCK_H
