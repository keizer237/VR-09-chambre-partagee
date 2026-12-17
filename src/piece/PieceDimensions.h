#pragma once

// =============================================================================
//  Les cotes de la chambre, en METRES, et a l'echelle 1.
//
//  Un seul endroit : le code de geometrie (Chambre), la camera (CameraVR) et
//  docs/PIECE.md doivent dire la meme chose. Une cote ecrite deux fois finit
//  toujours par diverger.
//
//  Repere du monde :
//    X : longueur du sol, de -PIECE_LONGUEUR/2 a +PIECE_LONGUEUR/2
//    Y : hauteur, 0 = sol
//    Z : largeur du sol, de -PIECE_LARGEUR/2 a +PIECE_LARGEUR/2
//  La piece est centree sur l'origine, ce qui rend les murs symetriques.
// =============================================================================

namespace vr09
{
    // --- La piece ---
    constexpr float PIECE_LONGUEUR = 7.00f; ///< axe X
    constexpr float PIECE_LARGEUR = 4.00f;  ///< axe Z
    constexpr float PIECE_HAUTEUR = 2.90f;  ///< du sol au plafond
    constexpr float MUR_EPAISSEUR = 0.10f;  ///< murs poses a l'exterieur

    // --- La porte (mur sud, z = +PIECE_LARGEUR/2) ---
    constexpr float PORTE_LARGEUR = 0.90f;
    constexpr float PORTE_HAUTEUR = 2.10f;
    constexpr float PORTE_CENTRE_X = 2.00f; ///< position du milieu de la porte

    // --- La fenetre (mur est, x = +PIECE_LONGUEUR/2) ---
    constexpr float FENETRE_LARGEUR = 1.00f;
    constexpr float FENETRE_HAUTEUR = 1.00f;
    constexpr float FENETRE_APPUI = 1.00f; ///< hauteur du bas de la fenetre
    constexpr float FENETRE_CENTRE_Z = 0.00f;

    // --- La tete et les deux yeux ---
    constexpr float YEUX_HAUTEUR = 1.65f; ///< hauteur des yeux pour une personne de taille normale (~1,75 m)
    constexpr float ECART_YEUX = 0.064f;  ///< ecart interpupillaire par defaut
    constexpr float ECART_YEUX_MIN = 0.050f;
    constexpr float ECART_YEUX_MAX = 0.075f;
    // Distance de l'ecran virtuel utilise pour construire les frustums
    // decales (off-axis) de chaque oeil. Un ecran plat a 1 m devant la tete.
    constexpr float ECRAN_VIRTUEL = 1.00f;
    constexpr float FOV_Y = 75.0f; ///< champ de vision vertical, en degres

    // --- Deplacement ---
    constexpr float VITESSE_MARCHE = 2.0f;     ///< m/s
    constexpr float VITESSE_ROTATION = 1.5f;   ///< rad/s
    constexpr float MARGE_MURS = 0.30f;        ///< on ne colle pas son oeil a un mur
}
