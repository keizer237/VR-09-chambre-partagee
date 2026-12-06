#include "../include/Collision.hpp"

bool Collision::Detecter(
    const Meuble& meubleA,
    const Meuble& meubleB)
{
    if (meubleA.GetX() + meubleA.GetLargeur() < meubleB.GetX())
        return false;

    if (meubleB.GetX() + meubleB.GetLargeur() < meubleA.GetX())
        return false;

    if (meubleA.GetZ() + meubleA.GetLongueur() < meubleB.GetZ())
        return false;

    if (meubleB.GetZ() + meubleB.GetLongueur() < meubleA.GetZ())
        return false;

    return true;
}