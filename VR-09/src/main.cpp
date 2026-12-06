#include <iostream>

#include "../include/Piece.hpp"
#include "../include/Meuble.hpp"
#include "../include/Collision.hpp"

int main()
{
    Piece chambre;

    Meuble lit(
        TypeMeuble::LitSuperpose,
        0.90f,
        2.00f,
        1.80f);

    Meuble bureau(
        TypeMeuble::Bureau,
        0.70f,
        1.20f,
        0.75f);

    lit.Deplacer(0.0f, 0.0f);
    bureau.Deplacer(0.5f, 0.5f);

    chambre.AjouterMeuble(lit);
    chambre.AjouterMeuble(bureau);

    std::cout << "===== VR-09 =====" << std::endl;

    std::cout << "Dimensions de la chambre :" << std::endl;
    std::cout << "Longueur : "
              << chambre.GetLongueur()
              << " m" << std::endl;

    std::cout << "Largeur : "
              << chambre.GetLargeur()
              << " m" << std::endl;

    std::cout << "Hauteur : "
              << chambre.GetHauteur()
              << " m" << std::endl;

    std::cout << std::endl;

    std::cout << "Porte : "
              << chambre.GetLargeurPorte()
              << " m x "
              << chambre.GetHauteurPorte()
              << " m"
              << std::endl;

    std::cout << "Fenetre : "
              << chambre.GetLargeurFenetre()
              << " m"
              << std::endl;

    std::cout << std::endl;

    if (Collision::Detecter(lit, bureau))
    {
        std::cout << "Collision detectee entre le lit et le bureau."
                  << std::endl;
    }
    else
    {
        std::cout << "Aucune collision."
                  << std::endl;
    }

    return 0;
}