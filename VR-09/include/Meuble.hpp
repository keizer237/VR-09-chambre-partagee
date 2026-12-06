#pragma once

enum class TypeMeuble
{
    LitSuperpose,
    Bureau,
    Armoire,
    Porte,
    Tiroir
};

class Meuble
{
public:
    Meuble(
        TypeMeuble type,
        float largeur,
        float longueur,
        float hauteur);

    void Deplacer(float x, float z);

    float GetX() const;
    float GetZ() const;

    float GetLargeur() const;
    float GetLongueur() const;
    float GetHauteur() const;

    TypeMeuble GetType() const;

private:
    TypeMeuble mType;

    float mX;
    float mZ;

    float mLargeur;
    float mLongueur;
    float mHauteur;
};