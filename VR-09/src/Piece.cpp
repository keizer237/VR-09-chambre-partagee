#include "../include/Piece.hpp"

Piece::Piece()
{
    mLargeur = 4.0f;
    mLongueur = 7.0f;
    mHauteur = 2.90f;

    mLargeurPorte = 0.90f;
    mHauteurPorte = 2.10f;

    mLargeurFenetre = 1.0f;
    mHauteurAppuiFenetre = 1.0f;
}

void Piece::AjouterMeuble(const Meuble& meuble)
{
    mMeubles.push_back(meuble);
}

float Piece::GetLargeur() const
{
    return mLargeur;
}

float Piece::GetLongueur() const
{
    return mLongueur;
}

float Piece::GetHauteur() const
{
    return mHauteur;
}

float Piece::GetLargeurPorte() const
{
    return mLargeurPorte;
}

float Piece::GetHauteurPorte() const
{
    return mHauteurPorte;
}

float Piece::GetLargeurFenetre() const
{
    return mLargeurFenetre;
}

float Piece::GetHauteurAppuiFenetre() const
{
    return mHauteurAppuiFenetre;
}