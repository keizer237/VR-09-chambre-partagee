#pragma once

#include <vector>

#include "Meuble.hpp"

class Piece
{
public:
    Piece();

    void AjouterMeuble(const Meuble& meuble);

    float GetLargeur() const;
    float GetLongueur() const;
    float GetHauteur() const;

    float GetLargeurPorte() const;
    float GetHauteurPorte() const;

    float GetLargeurFenetre() const;
    float GetHauteurAppuiFenetre() const;

private:
    float mLargeur;
    float mLongueur;
    float mHauteur;

    float mLargeurPorte;
    float mHauteurPorte;

    float mLargeurFenetre;
    float mHauteurAppuiFenetre;

    std::vector<Meuble> mMeubles;
};