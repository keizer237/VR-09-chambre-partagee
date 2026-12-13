#pragma once

#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKMath/NKMath.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu
{
    namespace renderer
    {
        class NkRender3D;
        class NkMeshSystem;
    }
}

namespace vr09
{
    // La piece vide, a l'echelle 1, construite en pavés (cube unitaire) et en
    // un plan pour le sol. Toutes les cotes viennent de PieceDimensions.h.
    class Chambre
    {
    public:

        // A appeler une fois, quand les maillages du renderer existent.
        void Build(
            nkentseu::renderer::NkMeshHandle cube,
            nkentseu::renderer::NkMeshHandle plane);

        // Soumet la geometrie deja construite a un renderer 3D. Appelee une
        // fois PAR OEIL : les deux yeux voient la meme piece.
        void Submit(nkentseu::renderer::NkRender3D *r3d) const;

        // Ajoute un meuble importe (maillage glTF/OBJ) a la piece. `boite`
        // est l'AABB local du maillage, `centre` sa position monde (le sol
        // est a y = 0).
        void AddMeuble(
            nkentseu::renderer::NkMeshHandle mesh,
            const nkentseu::math::NkVec3f &centre,
            const nkentseu::renderer::NkAABB &boite,
            const nkentseu::math::NkVec3f &teinte,
            float rugosite = 0.6f,
            float rotationYDeg = 0.f);

        const nkentseu::NkVector<
            nkentseu::renderer::NkDrawCall3D>&
        GetDrawCalls() const;

    private:

        nkentseu::NkVector<
            nkentseu::renderer::NkDrawCall3D> mDrawCalls;
    };
}
