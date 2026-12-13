#pragma once

#include "NKMath/NKMath.h"

namespace vr09
{
    class Collision
    {
    public:

        static void ClampPosition(
            nkentseu::math::NkVec3f& position);
    };
}