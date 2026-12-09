// ----------------------------------------------------------------------------
// palette.h
// Role : les deux jeux de couleurs du produit (clair et sombre), et rien d'autre.
// Module : refonte du design, Lot 1 (sprint 01)   Auteur : Stane   Date : 09/12/2026
// Remarque : c'est le SEUL fichier, avec palette.cpp, ou une couleur est ecrite.
//            theme.cpp ne fait que lire la palette courante ; aucun widget n'ecrit
//            de couleur. Les noms des membres disent l'USAGE, pas la teinte :
//            le jour ou l'accent passe du violet au vert, aucun appelant ne change.
//            Les valeurs sont choisies et VERIFIEES par les contrastes (WCAG 1.4.3
//            et 1.4.11) : voir test_theme.cpp, qui echoue si un seuil n'est pas tenu.
// ----------------------------------------------------------------------------
#ifndef PALETTE_H
#define PALETTE_H

#include <QString>

namespace Theme
{
struct Palette
{
    // --- Surfaces ---
    QString fond_application;
    QString fond_surface;
    QString fond_laterale;
    QString fond_laterale_survol;

    // --- Textes ---
    QString texte_principal;
    QString texte_secondaire;
    QString texte_sur_laterale;
    QString texte_sur_laterale_faible;
    QString texte_sur_laterale_eteint;
    // Texte pose sur un fond PLEIN (accent, negatif) : blanc, et c'est un ROLE.
    QString texte_sur_fond_plein;

    // --- Accent ---
    QString accent;          // remplissage (bouton principal, anneau, case cochee)
    // Accent employe comme TEXTE (element de menu selectionne). Distinct de `accent`
    // depuis le theme sombre : une teinte assez foncee pour porter du blanc n'est pas
    // assez claire pour etre lue sur une surface sombre. Deux roles, deux mesures.
    QString accent_texte;
    QString accent_clair;    // fond doux (survol, selection legere)
    QString accent_survol;
    QString selection;       // fond d'une ligne selectionnee dans un tableau

    // --- Etats ---
    QString positif;
    QString negatif;        // negatif employe comme TEXTE ou comme barre (lisible sur le fond)
    // Negatif employe comme FOND PLEIN (bouton danger). Distinct depuis le theme sombre :
    // un rouge assez clair pour etre lu sur du sombre (#f87171) ne porte plus de texte
    // blanc (2,77:1). Deux roles, deux mesures — meme raison que accent / accent_texte.
    QString negatif_plein;
    QString avertissement;
    QString alerte;          // pastille d'alerte du dock (FIX_DOCK-02)

    // --- Peinture du dock (dessine au QPainter, hors feuille de style) ---
    // Le dock ne passe pas par la feuille : il peint un panneau de verre, une ombre, des
    // tuiles en degrade et un reflet. Ces quatre roles sont la pour qu'il n'ecrive plus
    // aucune teinte en dur — sans quoi le theme sombre laisserait des tuiles blanches.
    QString ombre;          // teinte des ombres et des liseres (employe avec un alpha)
    QString reflet;         // trait clair du haut, effet de verre
    QString tuile_haut;     // haut du degrade d'une tuile
    QString tuile_bas;      // bas du degrade d'une tuile

    // --- Trait ---
    QString bordure;             // separation decorative (cartes)
    QString bordure_interaction; // contour d'un element interactif : seuil 3:1

    // Les deux jeux. Aucune autre fonction ne peut en inventer un troisieme.
    static Palette claire();
    static Palette sombre();
};

// --- Les teintes de l'interrupteur de theme (correctif 11) -------------------
// C'est le SEUL bloc qui ne depend pas du mode, et c'est voulu : ces six teintes sont
// celles du composant de JkHuger (Uiverse.io, licence MIT), pas celles du produit. Un
// interrupteur qui changerait de couleurs avec le theme ne dirait plus rien : sa piste est
// l'information (nuit bleu marine / jour cyan), et elle doit rester la meme en clair comme
// en sombre. Elles vivent ici pour la meme raison que les autres : aucune couleur ecrite
// dans un .cpp (regle RT-02, verifiee par tests_theme).
struct TeintesInterrupteur
{
    QString glissiere_sombre;   // background rgb(4,52,73)   — piste, mode sombre
    QString glissiere_claire;   // background rgb(0,195,255) — piste, mode clair (":checked")
    QString pastille;           // #fff
    QString ombre_pastille;     // inset 5px -5px 4px rgba(53,53,53,0.3), alpha compris
    QString soleil;             // #f5daaa
    QString halo;               // #f5deb4 (10, 20 et 30 px de flou)
    QString liseret_soleil;     // #efd3a3 (inset 0 0 2px)
    QString lune;               // #fff (le croissant est un disque blanc decale de 5px,-1px)

    // Les valeurs du composant, une seule fois.
    static TeintesInterrupteur fixes();
};
} // namespace Theme

#endif // PALETTE_H
