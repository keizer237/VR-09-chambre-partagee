#include "CameraVR.h"
#include "PieceDimensions.h"
#include "Collision.h"

#include <cmath>

namespace vr09
{
    using namespace nkentseu;
    using namespace nkentseu::math;

    namespace
    {
        constexpr float PI = 3.14159265358979323846f;

        float Radians(float degres)
        {
            return degres * PI / 180.f;
        }
    }

    CameraVR::CameraVR()
    {
        Reset();
    }

    void CameraVR::Reset()
    {
        // Au centre de la piece, a hauteur d'yeux de l'enfant, tournee vers
        // la porte (mur sud) : on voit toute la chambre d'un coup.
        mPosition = {0.0f, YEUX_HAUTEUR, 0.0f};
        mPredictedPos = mPosition;
        mPosePredictionEnabled = false;
        mYaw = 1.5708f; // vers le sud (la porte est au mur sud)
        mPitch = -0.05f;
        mRoll = 0.f;
        mEcartYeux = ECART_YEUX;
    }

    void CameraVR::SetPosition(const NkVec3f &position)
    {
        mPosition = position;
        Collision::ClampPosition(mPosition);
        if (!mPosePredictionEnabled) mPredictedPos = mPosition;
    }

    void CameraVR::SetPredictedPosition(const NkVec3f &p)
    {
        mPredictedPos = p;
        Collision::ClampPosition(mPredictedPos);
    }

    void CameraVR::SetPosePredictionEnabled(bool enabled)
    {
        mPosePredictionEnabled = enabled;
        if (!enabled) mPredictedPos = mPosition;
    }

    bool CameraVR::IsPosePredictionEnabled() const
    {
        return mPosePredictionEnabled;
    }

    const NkVec3f &CameraVR::GetPosition() const
    {
        return mPosition;
    }

    NkVec3f CameraVR::Forward() const
    {
        NkVec3f f;
        f.x = std::cos(mPitch) * std::cos(mYaw);
        f.y = std::sin(mPitch);
        f.z = std::cos(mPitch) * std::sin(mYaw);
        return f;
    }

    NkVec3f CameraVR::Right() const
    {
        // Perpendiculaire au cap, dans le plan du sol. L'axe Y de la tete
        // reste vertical : on ne roule pas la tete.
        NkVec3f r;
        r.x = -std::sin(mYaw);
        r.y = 0.f;
        r.z = std::cos(mYaw);
        return r;
    }

    NkVec3f CameraVR::Up() const
    {
        const NkVec3f f = Forward();
        const NkVec3f r = Right();
        // Vecteur vertical sans roulis : perpendiculaire a droite et a l'avant.
        NkVec3f up0;
        up0.x = r.y * f.z - r.z * f.y;
        up0.y = r.z * f.x - r.x * f.z;
        up0.z = r.x * f.y - r.y * f.x;
        // Application du roulis autour de l'avant.
        NkVec3f up;
        up.x = up0.x * std::cos(mRoll) - r.x * std::sin(mRoll);
        up.y = up0.y * std::cos(mRoll) - r.y * std::sin(mRoll);
        up.z = up0.z * std::cos(mRoll) - r.z * std::sin(mRoll);
        return up;
    }

    void CameraVR::Move(float avant, float droite)
    {
        const NkVec3f f = Forward();
        const NkVec3f r = Right();

        // On se deplace dans le plan du sol : la hauteur des yeux ne bouge
        // pas, sinon on s'envole en regardant le plafond.
        mPosition.x += (f.x * avant + r.x * droite);
        mPosition.z += (f.z * avant + r.z * droite);
        mPosition.y = YEUX_HAUTEUR;

        Collision::ClampPosition(mPosition);
    }

    void CameraVR::AddYaw(float radians)
    {
        mYaw += radians;

        // On garde le cap dans [-PI, PI] : les grands angles finissent par
        // perdre de la precision en float.
        while (mYaw > PI)
            mYaw -= 2.f * PI;
        while (mYaw < -PI)
            mYaw += 2.f * PI;
    }

    void CameraVR::AddPitch(float radians)
    {
        // On laisse la tete se renverser presque completement (comme un
        // vrai casque) : on garde une petite marge pour eviter le gimbal lock.
        constexpr float limite = 1.55f; // ~89 degres

        mPitch += radians;

        if (mPitch > limite)
            mPitch = limite;
        if (mPitch < -limite)
            mPitch = -limite;
    }

    void CameraVR::AddRoll(float radians)
    {
        mRoll += radians;

        // On garde le roulis dans [-PI, PI].
        while (mRoll > PI)
            mRoll -= 2.f * PI;
        while (mRoll < -PI)
            mRoll += 2.f * PI;
    }

    float CameraVR::GetYaw() const
    {
        return mYaw;
    }

    float CameraVR::GetPitch() const
    {
        return mPitch;
    }

    float CameraVR::GetRoll() const
    {
        return mRoll;
    }

    void CameraVR::SetEcartYeux(float metres)
    {
        if (metres < ECART_YEUX_MIN)
            metres = ECART_YEUX_MIN;
        if (metres > ECART_YEUX_MAX)
            metres = ECART_YEUX_MAX;

        mEcartYeux = metres;
    }

    float CameraVR::GetEcartYeux() const
    {
        return mEcartYeux;
    }

    renderer::NkCamera3DData CameraVR::EyeCamera(
        int eye,
        float aspect) const
    {
        renderer::NkCamera3DData d;

        const float demiEcart = mEcartYeux * 0.5f;
        const NkVec3f r = Right();
        const NkVec3f f = Forward();

        const NkVec3f basePos = mPosePredictionEnabled ? mPredictedPos : mPosition;

        // L'oeil est decale de +/- demi-ecart le long de l'axe droite.
        d.position = basePos + r * (demiEcart * static_cast<float>(eye));
        // Les deux yeux regardent DROIT DEVANT, en parallele : pas de
        // convergence, c'est la convention des casques (les images doivent
        // se superposer a l'infini).
        d.target = d.position + f;
        d.up = Up();

        d.fovY = FOV_Y;
        d.aspect = aspect;
        d.nearPlane = 0.05f;
        d.farPlane = 100.f;

        // Frustum DECALE (off-axis) : l'ecran virtuel reste centre sur la
        // tete, mais l'oeil, lui, est decale. Chaque oeil recoit donc une
        // projection differente, et les deux images se recouvrent
        // correctement quand on les regarde avec le bon ecart.
        const float demiHauteur =
            ECRAN_VIRTUEL * std::tan(Radians(FOV_Y) * 0.5f);
        const float demiLargeur = demiHauteur * aspect;
        const float decalage = demiEcart * static_cast<float>(eye);

        d.useFovAsym = true;
        d.fovLeft = std::atan((-demiLargeur - decalage) / ECRAN_VIRTUEL);
        d.fovRight = std::atan((demiLargeur - decalage) / ECRAN_VIRTUEL);
        d.fovUp = std::atan(demiHauteur / ECRAN_VIRTUEL);
        d.fovDown = -d.fovUp;

        return d;
    }
}
