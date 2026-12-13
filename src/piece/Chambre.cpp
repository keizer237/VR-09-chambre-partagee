#include "Chambre.h"
#include "PieceDimensions.h"

#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"

namespace vr09
{
    using namespace nkentseu;
    using namespace nkentseu::renderer;

    namespace
    {
        // Un pave pose dans la piece. `centre` est le centre geometrique,
        // `taille` les trois dimensions en metres. Le cube du kit est unitaire
        // (demi-etendue 0,5) : une echelle S donne donc une taille S.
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
        mDrawCalls.Clear();

        const float L = PIECE_LONGUEUR;
        const float W = PIECE_LARGEUR;
        const float H = PIECE_HAUTEUR;
        const float ep = MUR_EPAISSEUR;

        const float demiL = L * 0.5f;
        const float demiW = W * 0.5f;

        const NkVec3f grisSol = {0.55f, 0.55f, 0.58f};
        const NkVec3f roseMur = {0.84f, 0.61f, 0.55f};   // murs sur la longueur
        const NkVec3f bleuMur = {0.55f, 0.65f, 0.85f};   // murs sur la largeur
        const NkVec3f cremeMur = {0.86f, 0.84f, 0.79f};
        const NkVec3f blancPlafond = {0.94f, 0.93f, 0.90f};
        const NkVec3f boisPorte = {0.56f, 0.38f, 0.22f};
        const NkVec3f vitre = {0.68f, 0.82f, 0.92f};

        // ── Le sol : le plan du kit est unitaire, une echelle S donne un
        //    carre de cote S. Le poser a y = 0, c'est le niveau du sol.
        {
            NkDrawCall3D sol;
            sol.mesh = plane;
            sol.transform = NkMat4f::Scale({L, 1.f, W});
            sol.aabb = {{-demiL, 0.f, -demiW}, {demiL, 0.f, demiW}};
            sol.castShadow = false;
            sol.tint = grisSol;
            sol.metallic = 0.f;
            sol.roughness = 0.95f;
            mDrawCalls.PushBack(sol);
        }

        // ── Le plafond, pose AU-DESSUS des murs (y = H + ep/2). On l'oublie
        //    toujours, et le trou ne se voit qu'en levant les yeux.
        Pave(mDrawCalls, cube,
             {0.f, H + ep * 0.5f, 0.f},
             {L + 2.f * ep, ep, W + 2.f * ep},
             blancPlafond, 1.f);

        // ── Mur nord (z = -demiW), plein.
        Pave(mDrawCalls, cube,
             {0.f, H * 0.5f, -demiW - ep * 0.5f},
             {L + 2.f * ep, H, ep},
             roseMur);

        // ── Mur ouest (x = -demiL), plein.
        Pave(mDrawCalls, cube,
             {-demiL - ep * 0.5f, H * 0.5f, 0.f},
             {ep, H, W},
             bleuMur);

        // ── Mur sud (z = +demiW) AVEC LA PORTE.
        //    Un vrai trou, pas un panneau plaque : on decoupe le mur en trois
        //    morceaux autour de l'ouverture, sinon la porte ne s'ouvrira
        //    jamais vraiment (c'est le sujet de la semaine 3).
        {
            const float xMin = PORTE_CENTRE_X - PORTE_LARGEUR * 0.5f;
            const float xMax = PORTE_CENTRE_X + PORTE_LARGEUR * 0.5f;
            const float zMur = demiW + ep * 0.5f;

            // a gauche de la porte
            const float lg = xMin - (-demiL - ep);
            Pave(mDrawCalls, cube,
                 {(-demiL - ep + xMin) * 0.5f, H * 0.5f, zMur},
                 {lg, H, ep}, roseMur);

            // a droite de la porte
            const float ld = (demiL + ep) - xMax;
            Pave(mDrawCalls, cube,
                 {(xMax + demiL + ep) * 0.5f, H * 0.5f, zMur},
                 {ld, H, ep}, roseMur);

            // au-dessus de la porte (linteau)
            Pave(mDrawCalls, cube,
                 {PORTE_CENTRE_X, (PORTE_HAUTEUR + H) * 0.5f, zMur},
                 {PORTE_LARGEUR, H - PORTE_HAUTEUR, ep}, roseMur);

            // le battant, ferme pour l'instant, dans l'ouverture
            Pave(mDrawCalls, cube,
                 {PORTE_CENTRE_X, PORTE_HAUTEUR * 0.5f, demiW - 0.02f},
                 {PORTE_LARGEUR - 0.02f, PORTE_HAUTEUR - 0.02f, 0.04f},
                 boisPorte, 0.6f);
        }

        // ── Mur est (x = +demiL) AVEC LA FENETRE.
        //    Meme principe : quatre morceaux autour de l'ouverture.
        {
            const float zMin = FENETRE_CENTRE_Z - FENETRE_LARGEUR * 0.5f;
            const float zMax = FENETRE_CENTRE_Z + FENETRE_LARGEUR * 0.5f;
            const float yMin = FENETRE_APPUI;
            const float yMax = FENETRE_APPUI + FENETRE_HAUTEUR;
            const float xMur = demiL + ep * 0.5f;

            // sous la fenetre (l'appui)
            Pave(mDrawCalls, cube,
                 {xMur, yMin * 0.5f, 0.f},
                 {ep, yMin, W}, bleuMur);

            // au-dessus de la fenetre
            Pave(mDrawCalls, cube,
                 {xMur, (yMax + H) * 0.5f, 0.f},
                 {ep, H - yMax, W}, bleuMur);

            // a gauche de la fenetre (cote -Z)
            const float lg = zMin - (-demiW);
            Pave(mDrawCalls, cube,
                 {xMur, (yMin + yMax) * 0.5f, (-demiW + zMin) * 0.5f},
                 {ep, FENETRE_HAUTEUR, lg}, bleuMur);

            // a droite de la fenetre (cote +Z)
            const float ld = demiW - zMax;
            Pave(mDrawCalls, cube,
                 {xMur, (yMin + yMax) * 0.5f, (zMax + demiW) * 0.5f},
                 {ep, FENETRE_HAUTEUR, ld}, bleuMur);

            // le carreau, affleurant a l'interieur du mur
            Pave(mDrawCalls, cube,
                 {demiL + 0.02f, (yMin + yMax) * 0.5f, FENETRE_CENTRE_Z},
                 {0.02f, FENETRE_HAUTEUR, FENETRE_LARGEUR}, vitre, 0.1f);
        }

        // ── LE METRE VIRTUEL : une regle verticale d'un metre, en dix
        //    segments de 10 cm alternes. Elle sert a juger l'echelle de la
        //    piece a l'oeil, sans instrument.
        {
            const NkVec3f jaune = {0.92f, 0.76f, 0.12f};
            const NkVec3f noir = {0.10f, 0.10f, 0.10f};
            const float x = -demiL + 0.25f;
            const float z = -demiW + 0.25f;

            for (int i = 0; i < 10; ++i)
            {
                const float bas = 0.1f * static_cast<float>(i);
                Pave(mDrawCalls, cube,
                     {x, bas + 0.05f, z},
                     {0.05f, 0.1f, 0.05f},
                     (i % 2 == 0) ? jaune : noir, 0.8f);
            }
        }
    }

    void Chambre::AddMeuble(NkMeshHandle mesh,
                            const NkVec3f &centre,
                            const NkAABB &boite,
                            const NkVec3f &teinte,
                            float rugosite,
                            float rotationYDeg)
    {
        NkDrawCall3D dc;
        dc.mesh = mesh;
        dc.transform = NkMat4f::Translate(centre) *
                       NkMat4f::RotationY(nkentseu::math::NkAngle::FromDeg(rotationYDeg));
        dc.aabb = {{boite.min.x + centre.x,
                    boite.min.y + centre.y,
                    boite.min.z + centre.z},
                   {boite.max.x + centre.x,
                    boite.max.y + centre.y,
                    boite.max.z + centre.z}};
        dc.tint = teinte;
        dc.metallic = 0.f;
        dc.roughness = rugosite;
        mDrawCalls.PushBack(dc);
    }

    void Chambre::Submit(NkRender3D *r3d) const
    {
        for (usize i = 0; i < mDrawCalls.Size(); ++i)
        {
            r3d->Submit(mDrawCalls[i]);
        }
    }

    const NkVector<NkDrawCall3D>&
    Chambre::GetDrawCalls() const
    {
        return mDrawCalls;
    }
}
