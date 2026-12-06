#include "../include/Meuble.hpp"

Meuble::Meuble(
    TypeMeuble type,
    float largeur,
    float longueur,
    float hauteur)
    : mType(type),
      mX(0.0f),
      mZ(0.0f),
      mLargeur(largeur),
      mLongueur(longueur),
      mHauteur(hauteur)
{
}

void Meuble::Deplacer(float x, float z)
{
    mX = x;
    mZ = z;
}

float Meuble::GetX() const
{
    return mX;
}

float Meuble::GetZ() const
{
    return mZ;
}

float Meuble::GetLargeur() const
{
    return mLargeur;
}

float Meuble::GetLongueur() const
{
    return mLongueur;
}

float Meuble::GetHauteur() const
{
    return mHauteur;
}

TypeMeuble Meuble::GetType() const
{
    return mType;
}