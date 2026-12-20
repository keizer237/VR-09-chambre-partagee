#include "Chambre.h"
#include "PieceDimensions.h"
#include "Collision.h"

#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"

namespace vr09
{
    using namespace nkentseu;
    using namespace nkentseu::renderer;

    namespace
    {
        void Pave(NkVector<NkDrawCall3D> &out,
                  NkMeshHandle cube,
                  const NkVec3f &centre,
                  const NkVec3f &taille,
                  const NkVec3f &teinte,
                  float32 rugosite = 0.9f)
        {
            NkDrawCall3D dc;
            dc.mesh = cube;
            dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
            dc.aabb = {{centre.x - taille.x * 0.5f,
                        centre.y - taille.y * 0.5f,
                        centre.z - taille.z * 0.5f},
                       {centre.x + taille.x * 0.5f,
                        centre.y + taille.y * 0.5f,
                        centre.z + taille.z * 0.5f}};
            dc.tint = teinte;
            dc.metallic = 0.f;
            dc.roughness = rugosite;
            out.PushBack(dc);
        }
    }

    void Chambre::Build(NkMeshHandle cube, NkMeshHandle plane)
    {
        mRoomDrawCalls.Clear();
        mMeubles.Clear();

        const float L = PIECE_LONGUEUR;
        const float W = PIECE_LARGEUR;
        const float H = PIECE_HAUTEUR;
        const float ep = MUR_EPAISSEUR;

        const float demiL = L * 0.5f;
        const float demiW = W * 0.5f;

        const NkVec3f grisSol = {0.55f, 0.55f, 0.58f};
        const NkVec3f roseMur = {0.84f, 0.61f, 0.55f};
        const NkVec3f bleuMur = {0.55f, 0.65f, 0.85f};
        const NkVec3f cremeMur = {0.86f, 0.84f, 0.79f};
        const NkVec3f blancPlafond = {0.94f, 0.93f, 0.90f};
        const NkVec3f boisPorte = {0.56f, 0.38f, 0.22f};
        const NkVec3f vitre = {0.68f, 0.82f, 0.92f};

        // Sol en deux zones (une par enfant), pour visualiser le partage.
        {
            const NkVec3f zoneA = {0.55f, 0.62f, 0.55f};
            const NkVec3f zoneB = {0.62f, 0.55f, 0.62f};
            NkDrawCall3D solA;
            solA.mesh = plane;
            solA.transform = NkMat4f::Translate({-L * 0.25f, 0.f, 0.f}) *
                             NkMat4f::Scale({L * 0.5f, 1.f, W});
            solA.aabb = {{-demiL, 0.f, -demiW}, {0.f, 0.f, demiW}};
            solA.castShadow = false;
            solA.tint = zoneA;
            solA.metallic = 0.f;
            solA.roughness = 0.95f;
            mRoomDrawCalls.PushBack(solA);

            NkDrawCall3D solB;
            solB.mesh = plane;
            solB.transform = NkMat4f::Translate({L * 0.25f, 0.f, 0.f}) *
                             NkMat4f::Scale({L * 0.5f, 1.f, W});
            solB.aabb = {{0.f, 0.f, -demiW}, {demiL, 0.f, demiW}};
            solB.castShadow = false;
            solB.tint = zoneB;
            solB.metallic = 0.f;
            solB.roughness = 0.95f;
            mRoomDrawCalls.PushBack(solB);
        }

        Pave(mRoomDrawCalls, cube,
             {0.f, H + ep * 0.5f, 0.f},
             {L + 2.f * ep, ep, W + 2.f * ep},
             blancPlafond, 1.f);

        Pave(mRoomDrawCalls, cube,
             {0.f, H * 0.5f, -demiW - ep * 0.5f},
             {L + 2.f * ep, H, ep},
             roseMur);

        Pave(mRoomDrawCalls, cube,
             {-demiL - ep * 0.5f, H * 0.5f, 0.f},
             {ep, H, W},
             bleuMur);

        {
            const float xMin = PORTE_CENTRE_X - PORTE_LARGEUR * 0.5f;
            const float xMax = PORTE_CENTRE_X + PORTE_LARGEUR * 0.5f;
            const float zMur = demiW + ep * 0.5f;

            const float lg = xMin - (-demiL - ep);
            Pave(mRoomDrawCalls, cube,
                 {(-demiL - ep + xMin) * 0.5f, H * 0.5f, zMur},
                 {lg, H, ep}, roseMur);

            const float ld = (demiL + ep) - xMax;
            Pave(mRoomDrawCalls, cube,
                 {(xMax + demiL + ep) * 0.5f, H * 0.5f, zMur},
                 {ld, H, ep}, roseMur);

            Pave(mRoomDrawCalls, cube,
                 {PORTE_CENTRE_X, (PORTE_HAUTEUR + H) * 0.5f, zMur},
                 {PORTE_LARGEUR, H - PORTE_HAUTEUR, ep}, roseMur);

            // La porte est maintenant un objet articule (voir mDoors).
        }

        // Creation de la porte articulee de la chambre.
        {
            DoorInstance d;
            d.mesh = cube;
            d.hinge = {PORTE_CENTRE_X - (PORTE_LARGEUR - 0.02f) * 0.5f,
                       0.f,
                       demiW};
            d.width = PORTE_LARGEUR - 0.02f;
            d.height = PORTE_HAUTEUR - 0.02f;
            d.thickness = 0.04f;
            d.baseYawDeg = 0.f;
            d.angleDeg = 0.f;
            d.targetDeg = 0.f;
            d.speedDeg = 90.f;
            d.tint = boisPorte;
            d.colliding = false;
            mDoors.PushBack(d);
        }

        // Tiroir coulissant (dans le bureau de gauche).
        {
            DrawerInstance dr;
            dr.mesh = cube;
            dr.basePos = {-2.6f, 0.45f, 1.6f};
            dr.slideDir = {0.f, 0.f, -1.f}; // vers l'utilisateur
            dr.travel = 0.20f;
            dr.offset = 0.f;
            dr.target = 0.f;
            dr.speed = 0.8f;
            dr.width = 0.40f;
            dr.height = 0.10f;
            dr.depth = 0.25f;
            dr.tint = {0.90f, 0.60f, 0.39f};
            dr.colliding = false;
            mDrawers.PushBack(dr);
        }

        // Tiroir coulissant (dans le bureau de droite).
        {
            DrawerInstance dr;
            dr.mesh = cube;
            dr.basePos = {-1.0f, 0.45f, 1.6f};
            dr.slideDir = {0.f, 0.f, -1.f};
            dr.travel = 0.20f;
            dr.offset = 0.f;
            dr.target = 0.f;
            dr.speed = 0.8f;
            dr.width = 0.40f;
            dr.height = 0.10f;
            dr.depth = 0.25f;
            dr.tint = {0.90f, 0.60f, 0.39f};
            dr.colliding = false;
            mDrawers.PushBack(dr);
        }

        // Portes de l'armoire (3 panneaux pivotants).
        for (int i = 0; i < 3; ++i) {
            CabinetDoorInstance cd;
            cd.mesh = cube;
            float cx = 2.0f - 0.6f + i * 0.6f; // centres le long de X
            cd.hinge = {cx - 0.29f, 0.f, -1.97f};
            cd.baseYawDeg = 0.f;
            cd.angleDeg = 0.f;
            cd.targetDeg = 0.f;
            cd.speed = 120.f;
            cd.width = 0.58f;
            cd.height = 2.0f;
            cd.thickness = 0.04f;
            cd.tint = {0.70f, 0.55f, 0.40f};
            cd.colliding = false;
            mCabinetDoors.PushBack(cd);
        }

        {
            const float zMin = FENETRE_CENTRE_Z - FENETRE_LARGEUR * 0.5f;
            const float zMax = FENETRE_CENTRE_Z + FENETRE_LARGEUR * 0.5f;
            const float yMin = FENETRE_APPUI;
            const float yMax = FENETRE_APPUI + FENETRE_HAUTEUR;
            const float xMur = demiL + ep * 0.5f;

            Pave(mRoomDrawCalls, cube,
                 {xMur, yMin * 0.5f, 0.f},
                 {ep, yMin, W}, bleuMur);

            Pave(mRoomDrawCalls, cube,
                 {xMur, (yMax + H) * 0.5f, 0.f},
                 {ep, H - yMax, W}, bleuMur);

            const float lg = zMin - (-demiW);
            Pave(mRoomDrawCalls, cube,
                 {xMur, (yMin + yMax) * 0.5f, (-demiW + zMin) * 0.5f},
                 {ep, FENETRE_HAUTEUR, lg}, bleuMur);

            const float ld = demiW - zMax;
            Pave(mRoomDrawCalls, cube,
                 {xMur, (yMin + yMax) * 0.5f, (zMax + demiW) * 0.5f},
                 {ep, FENETRE_HAUTEUR, ld}, bleuMur);

            // La vitre est remplacee par le modele de fenetre coulissante (voir main.cpp).
        }

        // Regle verticale d'un metre (etaton) dans le coin nord-ouest.
        {
            const float rx = -demiL + 0.15f;
            const float rz = -demiW + 0.15f;
            for (int i = 0; i < 10; ++i) {
                const NkVec3f jaune = {0.95f, 0.85f, 0.10f};
                const NkVec3f noir = {0.10f, 0.10f, 0.10f};
                const NkVec3f teinte = (i % 2 == 0) ? jaune : noir;
                Pave(mRoomDrawCalls, cube,
                     {rx, 0.05f + i * 0.10f, rz},
                     {0.03f, 0.10f, 0.03f},
                     teinte, 0.5f);
            }
        }
    }

    int Chambre::AddMeuble(NkMeshHandle mesh,
                           const NkVec3f &centre,
                           const NkAABB &boite,
                           const NkVec3f &teinte,
                           float rugosite,
                           float rotationYDeg,
                           float rotationZDeg,
                           float scale,
                           const NkVector<MeublePart> &parts)
    {
        MeubleInstance m;
        m.mesh = mesh;
        m.localBounds = boite;
        m.position = centre;
        m.rotationYDeg = rotationYDeg;
        m.rotationZDeg = rotationZDeg;
        m.scale = scale;
        m.tint = teinte;
        m.roughness = rugosite;
        m.parts = parts;
        mMeubles.PushBack(m);
        return (int)mMeubles.Size() - 1;
    }

    void Chambre::Submit(NkRender3D *r3d) const
    {
        for (usize i = 0; i < mRoomDrawCalls.Size(); ++i)
        {
            r3d->Submit(mRoomDrawCalls[i]);
        }

        for (usize i = 0; i < mMeubles.Size(); ++i)
        {
            const MeubleInstance &m = mMeubles[i];
            NkMat4f baseTransform = NkMat4f::Translate(m.position) *
                                    NkMat4f::RotationY(nkentseu::math::NkAngle::FromDeg(m.rotationYDeg)) *
                                    NkMat4f::RotationZ(nkentseu::math::NkAngle::FromDeg(m.rotationZDeg)) *
                                    NkMat4f::Scale({m.scale, m.scale, m.scale});
            NkAABB wa = ComputeWorldAABB(m, m.position);
            if (!m.parts.Empty()) {
                for (usize p = 0; p < m.parts.Size(); ++p) {
                    const MeublePart &part = m.parts[p];
                    NkDrawCall3D dc;
                    dc.mesh = part.mesh;
                    dc.material = part.material;
                    dc.transform = baseTransform;
                    dc.aabb = wa;
                    dc.tint = IsMeubleColliding((int)i) ? NkVec3f{0.9f, 0.2f, 0.2f} : part.tint;
                    dc.metallic = part.metallic;
                    dc.roughness = part.roughness;
                    r3d->Submit(dc);
                }
            } else {
                NkDrawCall3D dc;
                dc.mesh = m.mesh;
                dc.transform = baseTransform;
                dc.aabb = wa;
                dc.tint = IsMeubleColliding((int)i) ? NkVec3f{0.9f, 0.2f, 0.2f} : m.tint;
                dc.metallic = 0.f;
                dc.roughness = m.roughness;
                r3d->Submit(dc);
            }
        }

        for (usize i = 0; i < mDoors.Size(); ++i)
        {
            const DoorInstance &d = mDoors[i];
            NkDrawCall3D dc;
            dc.mesh = d.mesh;
            const float rad = (d.baseYawDeg + d.angleDeg) * 3.14159265f / 180.f;
            const float c = std::cos(rad);
            const float s = std::sin(rad);
            const float cx = d.width * 0.5f;
            const float cy = d.height * 0.5f;
            const float cz = -d.thickness * 0.5f;
            const float rx = c * cx - s * cz;
            const float rz = s * cx + c * cz;
            NkVec3f worldCentre = {d.hinge.x + rx,
                                   d.hinge.y + cy,
                                   d.hinge.z + rz};
            dc.transform = NkMat4f::Translate(worldCentre) *
                           NkMat4f::RotationY(nkentseu::math::NkAngle::FromDeg(d.baseYawDeg + d.angleDeg)) *
                           NkMat4f::Scale({d.width, d.height, d.thickness});
            dc.aabb = ComputeDoorWorldAABB(d);
            dc.tint = d.colliding ? NkVec3f{0.9f, 0.2f, 0.2f} : d.tint;
            dc.metallic = 0.f;
            dc.roughness = 0.6f;
            r3d->Submit(dc);

            // Poignee de la porte (petit cylindre approxime par un cube).
            {
                const float rad = (d.baseYawDeg + d.angleDeg) * 3.14159265f / 180.f;
                const float c = std::cos(rad);
                const float s = std::sin(rad);
                const float hx = d.width - 0.08f;
                const float hy = d.height * 0.5f;
                const float hz = -d.thickness * 0.5f - 0.04f;
                const float rx = c * hx - s * hz;
                const float rz = s * hx + c * hz;
                NkDrawCall3D po;
                po.mesh = d.mesh;
                po.transform = NkMat4f::Translate({d.hinge.x + rx, d.hinge.y + hy, d.hinge.z + rz}) *
                               NkMat4f::RotationY(nkentseu::math::NkAngle::FromDeg(d.baseYawDeg + d.angleDeg)) *
                               NkMat4f::Scale({0.08f, 0.05f, 0.06f});
                po.aabb = {{d.hinge.x + rx - 0.04f, d.hinge.y + hy - 0.025f, d.hinge.z + rz - 0.03f},
                           {d.hinge.x + rx + 0.04f, d.hinge.y + hy + 0.025f, d.hinge.z + rz + 0.03f}};
                po.tint = {0.75f, 0.75f, 0.78f};
                po.metallic = 0.6f;
                po.roughness = 0.3f;
                r3d->Submit(po);
            }
        }

        // Tiroirs coulissants.
        for (usize i = 0; i < mDrawers.Size(); ++i) {
            const DrawerInstance &d = mDrawers[i];
            NkDrawCall3D dc;
            dc.mesh = d.mesh;
            NkVec3f centre = d.basePos + d.slideDir * d.offset;
            dc.transform = NkMat4f::Translate(centre) *
                           NkMat4f::Scale({d.width, d.height, d.depth});
            dc.aabb = ComputeDrawerWorldAABB(d);
            dc.tint = d.colliding ? NkVec3f{0.9f, 0.2f, 0.2f} : d.tint;
            dc.metallic = 0.f;
            dc.roughness = 0.6f;
            r3d->Submit(dc);
        }

        // Portes de l'armoire.
        for (usize i = 0; i < mCabinetDoors.Size(); ++i) {
            const CabinetDoorInstance &d = mCabinetDoors[i];
            const float rad = (d.baseYawDeg + d.angleDeg) * 3.14159265f / 180.f;
            const float c = std::cos(rad);
            const float s = std::sin(rad);
            const float cx = d.width * 0.5f;
            const float cy = d.height * 0.5f;
            const float cz = -d.thickness * 0.5f;
            const float rx = c * cx - s * cz;
            const float rz = s * cx + c * cz;
            NkVec3f worldCentre = {d.hinge.x + rx,
                                   d.hinge.y + cy,
                                   d.hinge.z + rz};
            NkDrawCall3D dc;
            dc.mesh = d.mesh;
            dc.transform = NkMat4f::Translate(worldCentre) *
                           NkMat4f::RotationY(nkentseu::math::NkAngle::FromDeg(d.baseYawDeg + d.angleDeg)) *
                           NkMat4f::Scale({d.width, d.height, d.thickness});
            dc.aabb = ComputeCabinetDoorWorldAABB(d);
            dc.tint = d.colliding ? NkVec3f{0.9f, 0.2f, 0.2f} : d.tint;
            dc.metallic = 0.1f;
            dc.roughness = 0.5f;
            r3d->Submit(dc);
        }

        // Fenetres coulissantes.
        for (usize i = 0; i < mSlidingWindows.Size(); ++i) {
            const SlidingWindowInstance &w = mSlidingWindows[i];
            NkDrawCall3D dc;
            dc.mesh = w.mesh;
            dc.material = w.material;
            NkVec3f centre = w.basePos + w.slideDir * w.offset;
            dc.transform = NkMat4f::Translate(centre) *
                           NkMat4f::RotationY(nkentseu::math::NkAngle::FromDeg(w.rotationYDeg)) *
                           NkMat4f::Scale({w.scale, w.scale, w.scale});
            dc.aabb = ComputeSlidingWindowWorldAABB(w);
            dc.tint = w.colliding ? NkVec3f{0.9f, 0.2f, 0.2f} : w.tint;
            dc.metallic = w.metallic;
            dc.roughness = w.roughness;
            r3d->Submit(dc);
        }
    }

    int Chambre::AddSlidingWindow(
        nkentseu::renderer::NkMeshHandle mesh,
        const nkentseu::math::NkVec3f &centre,
        const nkentseu::renderer::NkAABB &boite,
        const nkentseu::math::NkVec3f &teinte,
        float rotationYDeg,
        float scale,
        nkentseu::renderer::NkMatInstHandle material,
        float metallic,
        float roughness)
    {
        SlidingWindowInstance w;
        w.mesh = mesh;
        w.material = material;
        w.basePos = centre;
        w.basePos.y = centre.y - boite.min.y * scale;
        w.slideDir = {0.f, 0.f, 1.f}; // glissement horizontal (axe Z)
        w.travel = 0.4f;
        w.offset = 0.f;
        w.target = 0.f;
        w.speed = 1.0f;
        w.width = boite.Size().x * scale;
        w.height = boite.Size().y * scale;
        w.depth = boite.Size().z * scale;
        w.tint = teinte;
        w.metallic = metallic;
        w.roughness = roughness;
        w.scale = scale;
        w.rotationYDeg = rotationYDeg;
        w.colliding = false;
        mSlidingWindows.PushBack(w);
        return (int)mSlidingWindows.Size() - 1;
    }

    int Chambre::GetMeubleCount() const
    {
        return (int)mMeubles.Size();
    }

    NkVec3f Chambre::GetMeublePosition(int i) const
    {
        if (i < 0 || i >= (int)mMeubles.Size())
            return {0.f, 0.f, 0.f};
        return mMeubles[i].position;
    }

    void Chambre::SetMeublePosition(int i, const NkVec3f &p)
    {
        if (i < 0 || i >= (int)mMeubles.Size())
            return;
        mMeubles[i].position = p;
    }

    float Chambre::GetMeubleRotationY(int i) const
    {
        if (i < 0 || i >= (int)mMeubles.Size())
            return 0.f;
        return mMeubles[i].rotationYDeg;
    }

    void Chambre::SetMeubleRotationY(int i, float deg)
    {
        if (i < 0 || i >= (int)mMeubles.Size())
            return;
        mMeubles[i].rotationYDeg = deg;
    }

    float Chambre::GetMeubleRotationZ(int i) const
    {
        if (i < 0 || i >= (int)mMeubles.Size())
            return 0.f;
        return mMeubles[i].rotationZDeg;
    }

    void Chambre::SetMeubleRotationZ(int i, float deg)
    {
        if (i < 0 || i >= (int)mMeubles.Size())
            return;
        mMeubles[i].rotationZDeg = deg;
    }

    nkentseu::renderer::NkAABB Chambre::ComputeWorldAABB(
        const MeubleInstance &m,
        const nkentseu::math::NkVec3f &pos) const
    {
        using namespace nkentseu::math;
        const float radY = m.rotationYDeg * 3.14159265f / 180.f;
        const float cY = std::cos(radY);
        const float sY = std::sin(radY);
        const float radZ = m.rotationZDeg * 3.14159265f / 180.f;
        const float cZ = std::cos(radZ);
        const float sZ = std::sin(radZ);

        NkAABB a;
        a.min = {1e9f, 1e9f, 1e9f};
        a.max = {-1e9f, -1e9f, -1e9f};

        const float xs[2] = {m.localBounds.min.x * m.scale, m.localBounds.max.x * m.scale};
        const float ys[2] = {m.localBounds.min.y * m.scale, m.localBounds.max.y * m.scale};
        const float zs[2] = {m.localBounds.min.z * m.scale, m.localBounds.max.z * m.scale};
        for (int xi = 0; xi < 2; ++xi)
        for (int yi = 0; yi < 2; ++yi)
        for (int zi = 0; zi < 2; ++zi) {
            const float x = xs[xi], y = ys[yi], z = zs[zi];
            // Rotation autour de Z d'abord, puis autour de Y.
            const float xz = cZ * x - sZ * y;
            const float yz = sZ * x + cZ * y;
            const float zz = z;
            const float rx = cY * xz - sY * zz;
            const float rz = sY * xz + cY * zz;
            const float ry = yz;
            const float wx = pos.x + rx;
            const float wy = pos.y + ry;
            const float wz = pos.z + rz;
            if (wx < a.min.x) a.min.x = wx;
            if (wy < a.min.y) a.min.y = wy;
            if (wz < a.min.z) a.min.z = wz;
            if (wx > a.max.x) a.max.x = wx;
            if (wy > a.max.y) a.max.y = wy;
            if (wz > a.max.z) a.max.z = wz;
        }
        return a;
    }

    nkentseu::renderer::NkAABB Chambre::GetMeubleWorldAABB(int i) const
    {
        NkAABB a;
        if (i < 0 || i >= (int)mMeubles.Size())
            return a;
        return ComputeWorldAABB(mMeubles[i], mMeubles[i].position);
    }

    bool Chambre::IsMeubleColliding(int i) const
    {
        if (i < 0 || i >= (int)mMeubles.Size())
            return false;
        NkAABB a = GetMeubleWorldAABB(i);

        const float roomMinX = -PIECE_LONGUEUR * 0.5f;
        const float roomMaxX = PIECE_LONGUEUR * 0.5f;
        const float roomMinZ = -PIECE_LARGEUR * 0.5f;
        const float roomMaxZ = PIECE_LARGEUR * 0.5f;

        if (a.min.x < roomMinX || a.max.x > roomMaxX)
            return true;
        if (a.min.z < roomMinZ || a.max.z > roomMaxZ)
            return true;
        if (a.min.y < 0.f || a.max.y > PIECE_HAUTEUR)
            return true;

        for (int j = 0; j < (int)mMeubles.Size(); ++j) {
            if (j == i) continue;
            if (Collision::OverlapAABB(a, GetMeubleWorldAABB(j)))
                return true;
        }
        for (usize d = 0; d < mDoors.Size(); ++d) {
            if (Collision::OverlapAABB(a, ComputeDoorWorldAABB(mDoors[d])))
                return true;
        }
        return false;
    }

    bool Chambre::IsMeublePositionValid(int i, const NkVec3f &pos) const
    {
        if (i < 0 || i >= (int)mMeubles.Size())
            return false;
        NkAABB a = ComputeWorldAABB(mMeubles[i], pos);

        const float roomMinX = -PIECE_LONGUEUR * 0.5f;
        const float roomMaxX = PIECE_LONGUEUR * 0.5f;
        const float roomMinZ = -PIECE_LARGEUR * 0.5f;
        const float roomMaxZ = PIECE_LARGEUR * 0.5f;

        if (a.min.x < roomMinX || a.max.x > roomMaxX)
            return false;
        if (a.min.z < roomMinZ || a.max.z > roomMaxZ)
            return false;
        if (a.min.y < 0.f || a.max.y > PIECE_HAUTEUR)
            return false;

        for (int j = 0; j < (int)mMeubles.Size(); ++j) {
            if (j == i) continue;
            if (Collision::OverlapAABB(a, GetMeubleWorldAABB(j)))
                return false;
        }
        for (usize d = 0; d < mDoors.Size(); ++d) {
            if (Collision::OverlapAABB(a, ComputeDoorWorldAABB(mDoors[d])))
                return false;
        }
        return true;
    }

    NkVec3f Chambre::ClampMeubleToRoom(int i, const NkVec3f &pos) const
    {
        if (i < 0 || i >= (int)mMeubles.Size())
            return pos;
        NkVec3f r = pos;
        const MeubleInstance &m = mMeubles[i];

        const float roomMinX = -PIECE_LONGUEUR * 0.5f;
        const float roomMaxX = PIECE_LONGUEUR * 0.5f;
        const float roomMinZ = -PIECE_LARGEUR * 0.5f;
        const float roomMaxZ = PIECE_LARGEUR * 0.5f;

        NkAABB a = ComputeWorldAABB(m, r);
        if (a.min.x < roomMinX)
            r.x += roomMinX - a.min.x;
        a = ComputeWorldAABB(m, r);
        if (a.max.x > roomMaxX)
            r.x -= a.max.x - roomMaxX;

        a = ComputeWorldAABB(m, r);
        if (a.min.z < roomMinZ)
            r.z += roomMinZ - a.min.z;
        a = ComputeWorldAABB(m, r);
        if (a.max.z > roomMaxZ)
            r.z -= a.max.z - roomMaxZ;

        return r;
    }

    NkVec3f Chambre::GetMeubleHalfExtents(int i) const
    {
        if (i < 0 || i >= (int)mMeubles.Size())
            return {0.f, 0.f, 0.f};
        const NkAABB &b = mMeubles[i].localBounds;
        return {(b.max.x - b.min.x) * 0.5f * mMeubles[i].scale,
                (b.max.y - b.min.y) * 0.5f * mMeubles[i].scale,
                (b.max.z - b.min.z) * 0.5f * mMeubles[i].scale};
    }

    nkentseu::renderer::NkAABB Chambre::ComputeDoorWorldAABB(
        const DoorInstance &d) const
    {
        using namespace nkentseu::math;
        const float rad = (d.baseYawDeg + d.angleDeg) * 3.14159265f / 180.f;
        const float c = std::cos(rad);
        const float s = std::sin(rad);

        // Coins locaux de la porte relativement a la charniere.
        const float xs[2] = {0.f, d.width};
        const float ys[2] = {0.f, d.height};
        const float zs[2] = {-d.thickness, 0.f};

        NkAABB a;
        a.min = {1e9f, 1e9f, 1e9f};
        a.max = {-1e9f, -1e9f, -1e9f};
        for (int xi = 0; xi < 2; ++xi)
        for (int yi = 0; yi < 2; ++yi)
        for (int zi = 0; zi < 2; ++zi) {
            const float x = xs[xi], y = ys[yi], z = zs[zi];
            const float rx = c * x - s * z;
            const float rz = s * x + c * z;
            const float wx = d.hinge.x + rx;
            const float wy = d.hinge.y + y;
            const float wz = d.hinge.z + rz;
            if (wx < a.min.x) a.min.x = wx;
            if (wy < a.min.y) a.min.y = wy;
            if (wz < a.min.z) a.min.z = wz;
            if (wx > a.max.x) a.max.x = wx;
            if (wy > a.max.y) a.max.y = wy;
            if (wz > a.max.z) a.max.z = wz;
        }
        return a;
    }

    void Chambre::ToggleDoor()
    {
        for (usize i = 0; i < mDoors.Size(); ++i) {
            DoorInstance &d = mDoors[i];
            if (std::fabs(d.angleDeg) < 1.f)
                d.targetDeg = -90.f;
            else
                d.targetDeg = 0.f;
        }
    }

    void Chambre::UpdateDoors(float dt)
    {
        for (usize i = 0; i < mDoors.Size(); ++i) {
            DoorInstance &d = mDoors[i];

            // Animation fluide (easing) : on approche la cible avec une
            // vitesse proportionnelle a l'ecart, ce qui donne un demarrage
            // rapide et un arret doux, comme une vraie porte.
            float ecart = d.targetDeg - d.angleDeg;
            float step = ecart * (1.f - std::exp(-d.speedDeg * dt / 90.f));
            if (std::fabs(step) < 0.01f) step = (ecart > 0.f) ? 0.01f : -0.01f;
            if (std::fabs(ecart) < 0.05f) {
                d.angleDeg = d.targetDeg;
            } else {
                d.angleDeg += step;
            }

            // Detection de collision avec les meubles.
            NkAABB da = ComputeDoorWorldAABB(d);
            bool hit = false;
            for (int j = 0; j < (int)mMeubles.Size(); ++j) {
                if (Collision::OverlapAABB(da, GetMeubleWorldAABB(j))) {
                    hit = true;
                    break;
                }
            }
            if (hit && !d.colliding) {
                std::printf("[VR-09] porte genante : heurte un meuble\n");
            }
            // Si la porte heurte un meuble pendant l'ouverture, on l'arrete
            // a sa position courante pour ne pas traverser.
            if (hit && std::fabs(d.targetDeg) > std::fabs(d.angleDeg) + 1.f) {
                d.targetDeg = d.angleDeg;
            }
            d.colliding = hit;
        }
    }

    bool Chambre::IsDoorColliding() const
    {
        for (usize i = 0; i < mDoors.Size(); ++i) {
            if (mDoors[i].colliding)
                return true;
        }
        return false;
    }

    void Chambre::ToggleDrawer()
    {
        for (usize i = 0; i < mDrawers.Size(); ++i) ToggleDrawer((int)i);
    }

    void Chambre::ToggleDrawer(int i)
    {
        if (i < 0 || i >= (int)mDrawers.Size()) return;
        DrawerInstance &d = mDrawers[i];
        if (d.offset < d.travel * 0.5f)
            d.target = d.travel;
        else
            d.target = 0.f;
    }

    void Chambre::ToggleSlidingWindow()
    {
        for (usize i = 0; i < mSlidingWindows.Size(); ++i) ToggleSlidingWindow((int)i);
    }

    void Chambre::ToggleSlidingWindow(int i)
    {
        if (i < 0 || i >= (int)mSlidingWindows.Size()) return;
        SlidingWindowInstance &w = mSlidingWindows[i];
        if (w.offset < w.travel * 0.5f)
            w.target = w.travel;
        else
            w.target = 0.f;
    }

    int Chambre::GetDrawerCount() const
    {
        return (int)mDrawers.Size();
    }

    nkentseu::renderer::NkAABB Chambre::GetDrawerWorldAABB(int i) const
    {
        if (i < 0 || i >= (int)mDrawers.Size()) return {};
        return ComputeDrawerWorldAABB(mDrawers[i]);
    }

    void Chambre::UpdateDrawers(float dt)
    {
        for (usize i = 0; i < mDrawers.Size(); ++i) {
            DrawerInstance &d = mDrawers[i];
            float ecart = d.target - d.offset;
            float step = ecart * (1.f - std::exp(-d.speed * dt / 0.5f));
            if (std::fabs(step) < 1e-4f && std::fabs(ecart) > 1e-4f)
                step = (ecart > 0.f) ? 1e-4f : -1e-4f;
            if (std::fabs(ecart) < 1e-3f) {
                d.offset = d.target;
            } else {
                d.offset += step;
            }

            // Collision avec les meubles (on ignore le meuble parent, celui
            // dans lequel le tiroir est emboite).
            NkAABB da = ComputeDrawerWorldAABB(d);
            bool hit = false;
            for (int j = 0; j < (int)mMeubles.Size(); ++j) {
                NkAABB ma = GetMeubleWorldAABB(j);
                if (ma.min.x <= d.basePos.x && d.basePos.x <= ma.max.x &&
                    ma.min.z <= d.basePos.z && d.basePos.z <= ma.max.z) {
                    continue; // meuble parent
                }
                if (Collision::OverlapAABB(da, ma)) {
                    hit = true;
                    break;
                }
            }
            if (hit && !d.colliding) {
                std::printf("[VR-09] tiroir genant : heurte un meuble\n");
            }
            if (hit && d.target > d.offset) {
                d.target = d.offset;
            }
            d.colliding = hit;
        }
    }

    void Chambre::UpdateSlidingWindows(float dt)
    {
        for (usize i = 0; i < mSlidingWindows.Size(); ++i) {
            SlidingWindowInstance &w = mSlidingWindows[i];
            float ecart = w.target - w.offset;
            float step = ecart * (1.f - std::exp(-w.speed * dt / 0.5f));
            if (std::fabs(step) < 1e-4f && std::fabs(ecart) > 1e-4f)
                step = (ecart > 0.f) ? 1e-4f : -1e-4f;
            if (std::fabs(ecart) < 1e-3f) {
                w.offset = w.target;
            } else {
                w.offset += step;
            }
            // Collision avec les meubles (la fenetre ne doit pas traverser).
            NkAABB wa = ComputeSlidingWindowWorldAABB(w);
            bool hit = false;
            for (int j = 0; j < (int)mMeubles.Size(); ++j) {
                if (Collision::OverlapAABB(wa, GetMeubleWorldAABB(j))) {
                    hit = true;
                    break;
                }
            }
            if (hit && w.target > w.offset) {
                w.target = w.offset;
            }
            w.colliding = hit;
        }
    }

    int Chambre::GetSlidingWindowCount() const
    {
        return (int)mSlidingWindows.Size();
    }

    nkentseu::renderer::NkAABB Chambre::GetSlidingWindowWorldAABB(int i) const
    {
        if (i < 0 || i >= (int)mSlidingWindows.Size()) return {};
        return ComputeSlidingWindowWorldAABB(mSlidingWindows[i]);
    }

    nkentseu::renderer::NkAABB Chambre::ComputeSlidingWindowWorldAABB(
        const SlidingWindowInstance &w) const
    {
        NkAABB a;
        NkVec3f centre = w.basePos + w.slideDir * w.offset;
        a.min = {centre.x - w.width * 0.5f, centre.y - w.height * 0.5f, centre.z - w.depth * 0.5f};
        a.max = {centre.x + w.width * 0.5f, centre.y + w.height * 0.5f, centre.z + w.depth * 0.5f};
        return a;
    }

    nkentseu::renderer::NkAABB Chambre::ComputeDrawerWorldAABB(
        const DrawerInstance &d) const
    {
        NkAABB a;
        NkVec3f centre = d.basePos + d.slideDir * d.offset;
        a.min = {centre.x - d.width * 0.5f, centre.y - d.height * 0.5f, centre.z - d.depth * 0.5f};
        a.max = {centre.x + d.width * 0.5f, centre.y + d.height * 0.5f, centre.z + d.depth * 0.5f};
        return a;
    }

    void Chambre::ToggleCabinetDoor(int i)
    {
        if (i < 0 || i >= (int)mCabinetDoors.Size()) return;
        CabinetDoorInstance &d = mCabinetDoors[i];
        if (std::fabs(d.angleDeg) < 1.f)
            d.targetDeg = -90.f;
        else
            d.targetDeg = 0.f;
    }

    void Chambre::UpdateCabinetDoors(float dt)
    {
        for (usize i = 0; i < mCabinetDoors.Size(); ++i) {
            CabinetDoorInstance &d = mCabinetDoors[i];
            float ecart = d.targetDeg - d.angleDeg;
            float step = ecart * (1.f - std::exp(-d.speed * dt / 90.f));
            if (std::fabs(step) < 1e-3f && std::fabs(ecart) > 1e-3f)
                step = (ecart > 0.f) ? 1e-3f : -1e-3f;
            if (std::fabs(ecart) < 1e-2f) {
                d.angleDeg = d.targetDeg;
            } else {
                d.angleDeg += step;
            }
            // Collision avec les meubles (l'armoire elle-meme ignoree).
            NkAABB da = ComputeCabinetDoorWorldAABB(d);
            bool hit = false;
            for (int j = 0; j < (int)mMeubles.Size(); ++j) {
                NkAABB ma = GetMeubleWorldAABB(j);
                // L'armoire parente : centre dans son emprise.
                NkVec3f c = {(ma.min.x + ma.max.x) * 0.5f, 0.f, (ma.min.z + ma.max.z) * 0.5f};
                if (ma.min.x <= d.hinge.x && d.hinge.x <= ma.max.x &&
                    ma.min.z <= d.hinge.z && d.hinge.z <= ma.max.z) {
                    continue; // armoire parente
                }
                if (Collision::OverlapAABB(da, ma)) { hit = true; break; }
            }
            if (hit && d.targetDeg != d.angleDeg && d.targetDeg < d.angleDeg) {
                d.targetDeg = d.angleDeg;
            }
            d.colliding = hit;
        }
    }

    int Chambre::GetCabinetDoorCount() const
    {
        return (int)mCabinetDoors.Size();
    }

    nkentseu::renderer::NkAABB Chambre::GetCabinetDoorWorldAABB(int i) const
    {
        if (i < 0 || i >= (int)mCabinetDoors.Size()) return {};
        return ComputeCabinetDoorWorldAABB(mCabinetDoors[i]);
    }

    nkentseu::renderer::NkAABB Chambre::ComputeCabinetDoorWorldAABB(
        const CabinetDoorInstance &d) const
    {
        using namespace nkentseu::math;
        const float rad = (d.baseYawDeg + d.angleDeg) * 3.14159265f / 180.f;
        const float c = std::cos(rad);
        const float s = std::sin(rad);

        const float xs[2] = {0.f, d.width};
        const float ys[2] = {0.f, d.height};
        const float zs[2] = {-d.thickness, 0.f};

        NkAABB a;
        a.min = {1e9f, 1e9f, 1e9f};
        a.max = {-1e9f, -1e9f, -1e9f};
        for (int xi = 0; xi < 2; ++xi)
        for (int yi = 0; yi < 2; ++yi)
        for (int zi = 0; zi < 2; ++zi) {
            const float x = xs[xi], y = ys[yi], z = zs[zi];
            const float rx = c * x - s * z;
            const float rz = s * x + c * z;
            NkVec3f p = {d.hinge.x + rx, d.hinge.y + y, d.hinge.z + rz};
            a.min.x = std::min(a.min.x, p.x);
            a.min.y = std::min(a.min.y, p.y);
            a.min.z = std::min(a.min.z, p.z);
            a.max.x = std::max(a.max.x, p.x);
            a.max.y = std::max(a.max.y, p.y);
            a.max.z = std::max(a.max.z, p.z);
        }
        return a;
    }
}