#pragma once

#include "CameraVR.h"
#include "Chambre.h"

namespace vr09
{
    class Application
    {
    public:

        bool Init();
        void Run();
        void Shutdown();

    private:

        CameraVR mCamera;
        Chambre mChambre;
    };
}