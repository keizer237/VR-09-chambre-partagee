#pragma once

#include "Meuble.hpp"

class Collision
{
public:
    static bool Detecter(
        const Meuble& meubleA,
        const Meuble& meubleB);
};