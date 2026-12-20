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

        struct MeublePart
        {
            nkentseu::renderer::NkMeshHandle mesh;
            nkentseu::renderer::NkMatInstHandle material;
            // Couleur / PBR de la piece (utilises par le rendu raster, car
            // l'albedo de l'instance ne s'applique qu'au traceur de chemins).
            nkentseu::math::NkVec3f tint = {1.f, 1.f, 1.f};
            float metallic = 0.f;
            float roughness = 0.6f;
        };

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

        // Tiroir articule (coulissant) : ouverture/fermeture.
        void ToggleDrawer();
        void ToggleDrawer(int i);
        void UpdateDrawers(float dt);
        int GetDrawerCount() const;
        nkentseu::renderer::NkAABB GetDrawerWorldAABB(int i) const;

        // Portes d'armoire (articulees, pivotantes).
        void ToggleCabinetDoor(int i);
        void UpdateCabinetDoors(float dt);
        int GetCabinetDoorCount() const;
        nkentseu::renderer::NkAABB GetCabinetDoorWorldAABB(int i) const;

        // Fenetre coulissante (panneau qui glisse horizontalement).
        int AddSlidingWindow(
            nkentseu::renderer::NkMeshHandle mesh,
            const nkentseu::math::NkVec3f &centre,
            const nkentseu::renderer::NkAABB &boite,
            const nkentseu::math::NkVec3f &teinte,
            float rotationYDeg = 0.f,
            float scale = 1.f,
            nkentseu::renderer::NkMatInstHandle material = {},
            float metallic = 0.f,
            float roughness = 0.6f);
        void ToggleSlidingWindow();
        void ToggleSlidingWindow(int i);
        void UpdateSlidingWindows(float dt);
        int GetSlidingWindowCount() const;
        nkentseu::renderer::NkAABB GetSlidingWindowWorldAABB(int i) const;

        // Ajoute un meuble importe (maillage glTF/OBJ) a la piece. `boite`
        // est l'AABB local du maillage, `centre` sa position monde (le sol
        // est a y = 0). Renvoie l'indice du meuble dans la liste.
        int AddMeuble(
            nkentseu::renderer::NkMeshHandle mesh,
            const nkentseu::math::NkVec3f &centre,
            const nkentseu::renderer::NkAABB &boite,
            const nkentseu::math::NkVec3f &teinte,
            float rugosite = 0.6f,
            float rotationYDeg = 0.f,
            float rotationZDeg = 0.f,
            float scale = 1.f,
            const nkentseu::NkVector<MeublePart> &parts = {});

        int GetMeubleCount() const;
        nkentseu::math::NkVec3f GetMeublePosition(int i) const;
        void SetMeublePosition(int i, const nkentseu::math::NkVec3f &p);
        float GetMeubleRotationY(int i) const;
        void SetMeubleRotationY(int i, float deg);
        float GetMeubleRotationZ(int i) const;
        void SetMeubleRotationZ(int i, float deg);
        nkentseu::renderer::NkAABB GetMeubleWorldAABB(int i) const;
        nkentseu::math::NkVec3f GetMeubleHalfExtents(int i) const;
        // Vrai si le meuble sort de la piece ou chevauche un autre meuble.
        bool IsMeubleColliding(int i) const;

        // Le meuble peut-il etre pose a cette position (dans la piece et sans
        // chevaucher un autre meuble) ?
        bool IsMeublePositionValid(int i, const nkentseu::math::NkVec3f &pos) const;
        // Ramene la position pour que la boite englobante du meuble tienne
        // dans la piece (axes X et Z).
        nkentseu::math::NkVec3f ClampMeubleToRoom(int i, const nkentseu::math::NkVec3f &pos) const;

        private:

        struct MeubleInstance
        {
            nkentseu::renderer::NkMeshHandle mesh; // maillage combine (repli)
            nkentseu::renderer::NkAABB localBounds;
            nkentseu::math::NkVec3f position;
            float rotationYDeg;
            float rotationZDeg;
            float scale;
            nkentseu::math::NkVec3f tint;
            float roughness;
            nkentseu::NkVector<MeublePart> parts; // sous-maillages + materiaux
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

        struct DrawerInstance
        {
            nkentseu::renderer::NkMeshHandle mesh;
            nkentseu::math::NkVec3f basePos;
            nkentseu::math::NkVec3f slideDir; // direction d'ouverture (unitaire)
            float travel;   // course max (m)
            float offset;   // position courante le long de slideDir
            float target;   // cible
            float speed;    // m/s
            float width, height, depth;
            nkentseu::math::NkVec3f tint;
            bool colliding;
        };
        nkentseu::NkVector<DrawerInstance> mDrawers;

        struct CabinetDoorInstance
        {
            nkentseu::renderer::NkMeshHandle mesh;
            nkentseu::math::NkVec3f hinge; // point de pivot au sol
            float baseYawDeg;              // orientation de la porte fermee
            float angleDeg;                // angle courant
            float targetDeg;               // cible
            float speed;
            float width, height, thickness;
            nkentseu::math::NkVec3f tint;
            bool colliding;
        };
        nkentseu::NkVector<CabinetDoorInstance> mCabinetDoors;

        struct SlidingWindowInstance
        {
            nkentseu::renderer::NkMeshHandle mesh;
            nkentseu::renderer::NkMatInstHandle material;
            nkentseu::math::NkVec3f basePos;
            nkentseu::math::NkVec3f slideDir; // direction de glissement (unitaire)
            float travel;   // course max (m)
            float offset;   // position courante le long de slideDir
            float target;   // cible
            float speed;    // m/s
            float width, height, depth;
            nkentseu::math::NkVec3f tint;
            float metallic, roughness;
            float scale;
            float rotationYDeg;
            bool colliding;
        };
        nkentseu::NkVector<SlidingWindowInstance> mSlidingWindows;

        nkentseu::renderer::NkAABB ComputeDoorWorldAABB(
            const DoorInstance &d) const;
        nkentseu::renderer::NkAABB ComputeDrawerWorldAABB(
            const DrawerInstance &d) const;
        nkentseu::renderer::NkAABB ComputeCabinetDoorWorldAABB(
            const CabinetDoorInstance &d) const;
        nkentseu::renderer::NkAABB ComputeSlidingWindowWorldAABB(
            const SlidingWindowInstance &d) const;
    };
}