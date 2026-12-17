#include "Collision.h"
#include "PieceDimensions.h"

#include <cmath>

namespace vr09
{
    void Collision::ClampPosition(
        nkentseu::math::NkVec3f& position)
    {
        const float demiX = PIECE_LONGUEUR * 0.5f - MARGE_MURS;
        const float demiZ = PIECE_LARGEUR * 0.5f - MARGE_MURS;

        if (position.x < -demiX)
            position.x = -demiX;
        if (position.x > demiX)
            position.x = demiX;

        if (position.z < -demiZ)
            position.z = -demiZ;
        if (position.z > demiZ)
            position.z = demiZ;

        position.y = YEUX_HAUTEUR;
    }

    nkentseu::math::NkVec3f Collision::ClampObject(
        const nkentseu::math::NkVec3f& centre,
        const nkentseu::math::NkVec3f& demiEtendues)
    {
        nkentseu::math::NkVec3f p = centre;

        const float minX = -PIECE_LONGUEUR * 0.5f + demiEtendues.x;
        const float maxX = PIECE_LONGUEUR * 0.5f - demiEtendues.x;
        const float minZ = -PIECE_LARGEUR * 0.5f + demiEtendues.z;
        const float maxZ = PIECE_LARGEUR * 0.5f - demiEtendues.z;

        if (p.x < minX) p.x = minX;
        if (p.x > maxX) p.x = maxX;
        if (p.z < minZ) p.z = minZ;
        if (p.z > maxZ) p.z = maxZ;

        return p;
    }

    bool Collision::InsideRoom(
        const nkentseu::math::NkVec3f& centre,
        const nkentseu::math::NkVec3f& demiEtendues)
    {
        const float minX = -PIECE_LONGUEUR * 0.5f + demiEtendues.x;
        const float maxX = PIECE_LONGUEUR * 0.5f - demiEtendues.x;
        const float minZ = -PIECE_LARGEUR * 0.5f + demiEtendues.z;
        const float maxZ = PIECE_LARGEUR * 0.5f - demiEtendues.z;

        return centre.x >= minX && centre.x <= maxX &&
               centre.z >= minZ && centre.z <= maxZ;
    }

    bool Collision::OverlapAABB(
        const nkentseu::renderer::NkAABB& a,
        const nkentseu::renderer::NkAABB& b)
    {
        return !(a.max.x < b.min.x || a.min.x > b.max.x ||
                 a.max.y < b.min.y || a.min.y > b.max.y ||
                 a.max.z < b.min.z || a.min.z > b.max.z);
    }
}