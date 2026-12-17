#pragma once

#include "NKMath/NKMath.h"
#include "NKRenderer/Core/NkRendererTypes.h"

namespace vr09
{
    class Collision
    {
    public:

        // La tete reste dans la piece (plan du sol).
        static void ClampPosition(
            nkentseu::math::NkVec3f& position);

        // Place un objet (centre + demi-etendues) a l'interieur de la piece.
        static nkentseu::math::NkVec3f ClampObject(
            const nkentseu::math::NkVec3f& centre,
            const nkentseu::math::NkVec3f& demiEtendues);

        // L'objet (centre + demi-etendues) est-il entierement dans la piece ?
        static bool InsideRoom(
            const nkentseu::math::NkVec3f& centre,
            const nkentseu::math::NkVec3f& demiEtendues);

        // Deux AABB se chevauchent-ils ?
        static bool OverlapAABB(
            const nkentseu::renderer::NkAABB& a,
            const nkentseu::renderer::NkAABB& b);
    };
}