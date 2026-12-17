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

            Pave(mRoomDrawCalls, cube,
                 {demiL + 0.02f, (yMin + yMax) * 0.5f, FENETRE_CENTRE_Z},
                 {0.02f, FENETRE_HAUTEUR, FENETRE_LARGEUR}, vitre, 0.1f);
        }

        {
            const NkVec3f jaune = {0.92f, 0.76f, 0.12f};
            const NkVec3f noir = {0.10f, 0.10f, 0.10f};
            const float x = -demiL + 0.25f;
            const float z = -demiW + 0.25f;

            for (int i = 0; i < 10; ++i)
            {
                const float bas = 0.1f * static_cast<float>(i);
                Pave(mRoomDrawCalls, cube,
                     {x, bas + 0.05f, z},
                     {0.05f, 0.1f, 0.05f},
                     (i % 2 == 0) ? jaune : noir, 0.8f);
            }
        }
    }

    int Chambre::AddMeuble(NkMeshHandle mesh,
                           const NkVec3f &centre,
                           const NkAABB &boite,
                           const NkVec3f &teinte,
                           float rugosite,
                           float rotationYDeg)
    {
        MeubleInstance m;
        m.mesh = mesh;
        m.localBounds = boite;
        m.position = centre;
        m.rotationYDeg = rotationYDeg;
        m.tint = teinte;
        m.roughness = rugosite;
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
            NkDrawCall3D dc;
            dc.mesh = m.mesh;
            dc.transform = NkMat4f::Translate(m.position) *
                           NkMat4f::RotationY(nkentseu::math::NkAngle::FromDeg(m.rotationYDeg));
            NkAABB wa = ComputeWorldAABB(m, m.position);
            dc.aabb = wa;
            dc.tint = m.tint;
            dc.metallic = 0.f;
            dc.roughness = m.roughness;
            r3d->Submit(dc);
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
        }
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

    nkentseu::renderer::NkAABB Chambre::ComputeWorldAABB(
        const MeubleInstance &m,
        const nkentseu::math::NkVec3f &pos) const
    {
        using namespace nkentseu::math;
        const float rad = m.rotationYDeg * 3.14159265f / 180.f;
        const float c = std::cos(rad);
        const float s = std::sin(rad);

        NkAABB a;
        a.min = {1e9f, 1e9f, 1e9f};
        a.max = {-1e9f, -1e9f, -1e9f};

        const float xs[2] = {m.localBounds.min.x, m.localBounds.max.x};
        const float ys[2] = {m.localBounds.min.y, m.localBounds.max.y};
        const float zs[2] = {m.localBounds.min.z, m.localBounds.max.z};
        for (int xi = 0; xi < 2; ++xi)
        for (int yi = 0; yi < 2; ++yi)
        for (int zi = 0; zi < 2; ++zi) {
            const float x = xs[xi], y = ys[yi], z = zs[zi];
            const float rx = c * x - s * z;
            const float rz = s * x + c * z;
            const float wx = pos.x + rx;
            const float wy = pos.y + y;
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
        return {(b.max.x - b.min.x) * 0.5f,
                (b.max.y - b.min.y) * 0.5f,
                (b.max.z - b.min.z) * 0.5f};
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
            float step = d.speedDeg * dt;
            if (d.angleDeg < d.targetDeg) {
                d.angleDeg += step;
                if (d.angleDeg > d.targetDeg) d.angleDeg = d.targetDeg;
            } else if (d.angleDeg > d.targetDeg) {
                d.angleDeg -= step;
                if (d.angleDeg < d.targetDeg) d.angleDeg = d.targetDeg;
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
}