// ----------------------------------------------------------------------------
// palette.cpp
// Role : les valeurs des deux palettes (voir palette.h).
// Module : refonte du design, Lot 1 (sprint 01)   Auteur : Stane   Date : 09/12/2026
// Remarque : chaque rapport de contraste cite dans ce fichier a ete calcule, puis
//            verifie par test_theme.cpp. Les valeurs du theme clair sont celles du
//            produit depuis M8-U : le sprint 01 ne change AUCUN pixel en clair.
// ----------------------------------------------------------------------------
#include "ui/palette.h"

namespace Theme
{
Palette Palette::claire()
{
    Palette palette;

    palette.fond_application = QStringLiteral("#f4f6fb");
    palette.fond_surface     = QStringLiteral("#ffffff");
    palette.fond_laterale    = QStringLiteral("#151a23");
    palette.fond_laterale_survol = QStringLiteral("#1f2632");

    palette.texte_principal  = QStringLiteral("#111827");   // 16,41:1 sur le fond de l'application
    // Mesure du 03/12/2026 (critere 5) : #6b7280 sur #f4f6fb donne 4,47:1, sous le seuil de
    // 4,5:1 ; #575f6b donne 5,97:1 et 6,45:1 sur blanc. C'est pour cela, et seulement cela,
    // que la teinte avait change.
    palette.texte_secondaire = QStringLiteral("#575f6b");
    palette.texte_sur_laterale        = QStringLiteral("#e5e7eb");   // 14,09:1
    palette.texte_sur_laterale_faible = QStringLiteral("#b6bec9");   //  9,30:1
    palette.texte_sur_laterale_eteint = QStringLiteral("#8b95a5");   //  5,76:1
    palette.texte_sur_fond_plein      = QStringLiteral("#ffffff");   //  6,29:1 sur l'accent

    palette.accent       = QStringLiteral("#4f46e5");
    palette.accent_texte = QStringLiteral("#4f46e5");   // meme teinte qu'en clair : 5,62:1
    palette.accent_clair = QStringLiteral("#eef2ff");
    palette.accent_survol = QStringLiteral("#4338ca");
    // Fond d'une ligne selectionnee : plus soutenu que accent_clair, sinon il ne se
    // distingue pas dans un tableau sans grille (mesure du 03/12, page Transactions).
    palette.selection    = QStringLiteral("#dfe3ff");   // 14,00:1 avec le texte principal

    palette.positif      = QStringLiteral("#047857");   //  5,48:1 sur blanc
    palette.negatif      = QStringLiteral("#b91c1c");   //  6,47:1 sur blanc
    // En clair, le fond du bouton danger EST le rouge du texte : aucun pixel ne change.
    palette.negatif_plein = QStringLiteral("#b91c1c");   //  6,47:1 avec le blanc
    palette.avertissement = QStringLiteral("#92400e");  //  7,09:1 sur blanc
    // Meme valeur que la premiere teinte de la palette des categories, et c'est assume :
    // l'une est un choix de l'utilisateur, l'autre un etat du produit.
    palette.alerte       = QStringLiteral("#ff453a");   //  3,41:1 (indicateur, pas du texte)

    // Meme valeur que le QColor(24,24,27) ecrit en dur dans dock.cpp avant le sprint 01 :
    // en clair, la peinture du dock est donc identique au pixel.
    palette.ombre      = QStringLiteral("#18181b");
    palette.reflet     = QStringLiteral("#ffffff");
    palette.tuile_haut = QStringLiteral("#ffffff");
    palette.tuile_bas  = QStringLiteral("#f6f6f8");

    palette.bordure             = QStringLiteral("#e5e7eb");   // decorative : 1,15:1, assume
    // Mesure du 05/12/2026 (lot U-6) : la teinte la plus claire qui tienne le seuil de 3:1
    // sur LES DEUX fonds du produit (3,64:1 sur blanc, 3,37:1 sur le fond de l'application).
    palette.bordure_interaction = QStringLiteral("#7d8794");

    return palette;
}

Palette Palette::sombre()
{
    Palette palette;

    palette.fond_application = QStringLiteral("#12151b");
    palette.fond_surface     = QStringLiteral("#191d25");
    palette.fond_laterale    = QStringLiteral("#0c0e13");
    palette.fond_laterale_survol = QStringLiteral("#1a1f2b");

    palette.texte_principal  = QStringLiteral("#e8ecf3");   // 15,43:1 et 14,25:1
    palette.texte_secondaire = QStringLiteral("#a3adbb");   //  8,05:1 et  7,44:1
    palette.texte_sur_laterale        = QStringLiteral("#e8ecf3");   // 16,29:1
    palette.texte_sur_laterale_faible = QStringLiteral("#b6bec9");   // 10,29:1
    palette.texte_sur_laterale_eteint = QStringLiteral("#8b95a5");   //  6,38:1
    palette.texte_sur_fond_plein      = QStringLiteral("#ffffff");   //  4,88:1 sur l'accent

    // L'accent du sombre est plus clair que celui du clair, mais pas autant qu'un
    // #7c83f7 : il doit encore porter du texte blanc (4,88:1). Il sert aussi d'anneau
    // de focus sur le fond de l'application (3,75:1, seuil 3:1 tenu).
    palette.accent        = QStringLiteral("#5b5ef0");
    // Lu comme du TEXTE (element de menu selectionne) : 5,15:1 sur accent_clair.
    palette.accent_texte  = QStringLiteral("#8b93fb");
    palette.accent_clair  = QStringLiteral("#232a45");
    palette.accent_survol = QStringLiteral("#6d70f2");
    palette.selection     = QStringLiteral("#2b3550");   // 10,26:1 avec le texte principal

    palette.positif       = QStringLiteral("#34d399");   //  8,78:1 sur la surface
    palette.negatif       = QStringLiteral("#f87171");   //  6,10:1 sur la surface
    // Rouge du bouton danger : plus clair que #b91c1c (qui ne se detache pas du fond sombre,
    // 2,83:1), assez fonce pour porter du blanc (4,83:1) et lisible comme forme (3,75:1).
    palette.negatif_plein = QStringLiteral("#dc2626");
    palette.avertissement = QStringLiteral("#fbbf24");   // 10,11:1 sur la surface
    palette.alerte        = QStringLiteral("#ff453a");   //  4,96:1 sur la surface

    // En sombre, l'ombre devient noire et les tuiles prennent la teinte de la surface :
    // un panneau clair au milieu d'une page sombre serait le plus visible des oublis.
    palette.ombre      = QStringLiteral("#000000");
    palette.reflet     = QStringLiteral("#4a5262");
    palette.tuile_haut = QStringLiteral("#242a36");
    palette.tuile_bas  = QStringLiteral("#1b202a");

    palette.bordure = QStringLiteral("#2c333f");         // decorative, tres discrete
    // 3,49:1 sur le fond de l'application, 3,22:1 sur la surface : le seuil de 3:1 pour un
    // contour d'element interactif est tenu sur les deux fonds, comme en clair.
    palette.bordure_interaction = QStringLiteral("#636d7c");

    return palette;
}

// --- Les teintes de l'interrupteur de theme (correctif 11) -------------------
// Recopiees telles quelles du composant de JkHuger (Uiverse.io, licence MIT) : ce sont des
// valeurs de REFERENCE, pas des choix de gout. Les modifier, c'est s'eloigner de l'image de
// reference conservee dans PREUVES/ — et RAPPORT_VALIDATION.md dit alors de combien.
TeintesInterrupteur TeintesInterrupteur::fixes()
{
    TeintesInterrupteur teintes;
    teintes.glissiere_sombre = QStringLiteral("#043449");   // rgb(  4, 52, 73)
    teintes.glissiere_claire = QStringLiteral("#00c3ff");   // rgb(  0,195,255)
    teintes.pastille         = QStringLiteral("#ffffff");   // #fff
    // rgba(53,53,53,0.3) : Qt lit l'alpha en tete (#AARRGGBB), 0x4d = 77 = 0,302.
    teintes.ombre_pastille   = QStringLiteral("#4d353535");
    teintes.soleil           = QStringLiteral("#f5daaa");
    teintes.halo             = QStringLiteral("#f5deb4");
    teintes.liseret_soleil   = QStringLiteral("#efd3a3");
    teintes.lune             = QStringLiteral("#ffffff");
    return teintes;
}
} // namespace Theme
