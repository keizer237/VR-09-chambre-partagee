#include "Collision.h"
#include "PieceDimensions.h"

namespace vr09
{
    void Collision::ClampPosition(
        nkentseu::math::NkVec3f& position)
    {
        // La piece est centree sur l'origine (cf. PieceDimensions.h) : les
        // murs interieurs sont a +/- (cote/2). On garde une marge, sinon
        // l'oeil traverse le mur et ne voit plus rien.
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

        // La tete reste a hauteur d'yeux.
        position.y = YEUX_HAUTEUR;
    }
}
