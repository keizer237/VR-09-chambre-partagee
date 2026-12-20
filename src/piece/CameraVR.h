#pragma once

#include "NKRenderer/Core/NkCamera.h"
#include "NKMath/NKMath.h"

namespace vr09
{
    // La tete et ses deux yeux.
    //
    // La tete a UNE pose (position + orientation) ; chaque oeil en derive sa
    // propre camera : meme orientation, position decalee de +/- ECART/2 le long
    // de l'axe droite. Les projections sont decalees elles aussi (frustum
    // off-axis), comme sur un vrai casque : sans cela les deux images
    // seraient identiques et il n'y aurait pas de relief.
    class CameraVR
    {
    public:

        CameraVR();

        void Reset();

        void SetPosition(const nkentseu::math::NkVec3f &position);
        const nkentseu::math::NkVec3f &GetPosition() const;

        // Prediction de pose (pour la cadence) : position anticipee utilisee
        // au rendu quand elle est activee.
        void SetPredictedPosition(const nkentseu::math::NkVec3f &p);
        void SetPosePredictionEnabled(bool enabled);
        bool IsPosePredictionEnabled() const;

        // Deplacement dans le plan du sol, dans le repere de la tete.
        void Move(float avant, float droite);

        void AddYaw(float radians);
        void AddPitch(float radians);
        void AddRoll(float radians);

        float GetYaw() const;
        float GetPitch() const;
        float GetRoll() const;

        void SetEcartYeux(float metres);
        float GetEcartYeux() const;

        nkentseu::math::NkVec3f Forward() const;
        nkentseu::math::NkVec3f Right() const;
        nkentseu::math::NkVec3f Up() const;

        // eye = -1 (gauche) ou +1 (droite).
        // `aspect` est le rapport largeur/hauteur de l'image d'UN oeil.
        nkentseu::renderer::NkCamera3DData EyeCamera(
            int eye,
            float aspect) const;

    private:

        nkentseu::math::NkVec3f mPosition;
        nkentseu::math::NkVec3f mPredictedPos;
        bool mPosePredictionEnabled;

        float mYaw;
        float mPitch;
        float mRoll;
        float mEcartYeux;
    };
}
