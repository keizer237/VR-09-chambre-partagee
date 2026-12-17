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

        // Porte articulee de la chambre : bascule ouverte/fermee.
        void ToggleDoor();
        void UpdateDoors(float dt);
        bool IsDoorColliding() const;

        // Ajoute un meuble importe (maillage glTF/OBJ) a la piece. `boite`
        // est l'AABB local du maillage, `centre` sa position monde (le sol
        // est a y = 0). Renvoie l'indice du meuble dans la liste.
        int AddMeuble(
            nkentseu::renderer::NkMeshHandle mesh,
            const nkentseu::math::NkVec3f &centre,
            const nkentseu::renderer::NkAABB &boite,
            const nkentseu::math::NkVec3f &teinte,
            float rugosite = 0.6f,
            float rotationYDeg = 0.f);

        int GetMeubleCount() const;
        nkentseu::math::NkVec3f GetMeublePosition(int i) const;
        void SetMeublePosition(int i, const nkentseu::math::NkVec3f &p);
        float GetMeubleRotationY(int i) const;
        nkentseu::renderer::NkAABB GetMeubleWorldAABB(int i) const;
        nkentseu::math::NkVec3f GetMeubleHalfExtents(int i) const;

        // Le meuble peut-il etre pose a cette position (dans la piece et sans
        // chevaucher un autre meuble) ?
        bool IsMeublePositionValid(int i, const nkentseu::math::NkVec3f &pos) const;
        // Ramene la position pour que la boite englobante du meuble tienne
        // dans la piece (axes X et Z).
        nkentseu::math::NkVec3f ClampMeubleToRoom(int i, const nkentseu::math::NkVec3f &pos) const;

    private:

        struct MeubleInstance
        {
            nkentseu::renderer::NkMeshHandle mesh;
            nkentseu::renderer::NkAABB localBounds;
            nkentseu::math::NkVec3f position;
            float rotationYDeg;
            nkentseu::math::NkVec3f tint;
            float roughness;
        };

        // Boite englobante monde d'un meuble place a `pos` (tient compte de
        // la rotation autour de Y).
        nkentseu::renderer::NkAABB ComputeWorldAABB(
            const MeubleInstance &m,
            const nkentseu::math::NkVec3f &pos) const;

        nkentseu::NkVector<
            nkentseu::renderer::NkDrawCall3D> mRoomDrawCalls;
        nkentseu::NkVector<MeubleInstance> mMeubles;

        struct DoorInstance
        {
            nkentseu::renderer::NkMeshHandle mesh;
            nkentseu::math::NkVec3f hinge;
            float width;
            float height;
            float thickness;
            float baseYawDeg;
            float angleDeg;
            float targetDeg;
            float speedDeg;
            nkentseu::math::NkVec3f tint;
            bool colliding;
        };
        nkentseu::NkVector<DoorInstance> mDoors;

        nkentseu::renderer::NkAABB ComputeDoorWorldAABB(
            const DoorInstance &d) const;
    };
}