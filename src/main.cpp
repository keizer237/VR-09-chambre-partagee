#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkMouseEvent.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"

#include "piece/CameraVR.h"
#include "piece/Chambre.h"
#include "piece/PieceDimensions.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cmath>

using namespace nkentseu;
using namespace nkentseu::renderer;
using namespace vr09;

static void ConfigureAppData(NkAppData &d) { d.appName = "VR-09"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {
    uint64 EnvU64(const char *nom, uint64 defaut) {
        const char *t = getenv(nom);
        if (t == nullptr || *t == '\0') return defaut;
        return (uint64)strtoull(t, nullptr, 10);
    }
}

int nkmain(const NkEntryState &state) {
    (void)state;

    NkWindowConfig cfg;
    cfg.title = "VR-09 - Chambre partagee";
    cfg.width = 1280;
    cfg.height = 720;
    cfg.centered = true;
    cfg.vsync = true;

    NkWindow fenetre(cfg);
    if (!fenetre.IsValid()) {
        std::printf("[VR-09] la fenetre n'a pas pu s'ouvrir\n");
        return 1;
    }

    NkDeviceInitInfo devInit{};
    devInit.surface = fenetre.GetSurfaceDesc();
    devInit.width = fenetre.GetSize().x;
    devInit.height = fenetre.GetSize().y;

    NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
    if (device == nullptr) {
        std::printf("[VR-09] aucune API graphique disponible\n");
        return 1;
    }

    // Renderer d'ecran (2D) : possede l'image.
    NkRendererConfig cfgEcran =
        NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height);
    NkRenderer *rEcran = NkRenderer::Create(device, cfgEcran);
    if (rEcran == nullptr || !rEcran->Initialize()) {
        std::printf("[VR-09] le renderer d'ecran n'a pas pu s'initialiser\n");
        NkDeviceFactory::Destroy(device);
        return 1;
    }

    // Cible hors ecran : taille pleine de la fenetre (le kit 1.1.0 exige
    // une cible aux dimensions de la swapchain pour eviter DEVICE_LOST).
    NkOffscreenDesc od;
    od.width = devInit.width;
    od.height = devInit.height;
    od.hasDepth = true;
    od.hdr = false;
    od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
    od.readable = true;
    od.readback = true;
    od.name = "VR09_Oeil";

    NkOffscreenTarget *cible = rEcran->CreateOffscreen(od);
    if (cible == nullptr) {
        std::printf("[VR-09] cible hors ecran refusee\n");
        NkRenderer::Destroy(rEcran);
        NkDeviceFactory::Destroy(device);
        return 1;
    }

    NkRendererConfig cfgScene =
        NkRendererConfig::ForGame(devInit.api, devInit.width, devInit.height);
    cfgScene.Disable(NK_SS_RENDER2D);
    cfgScene.Disable(NK_SS_TEXT);
    cfgScene.Disable(NK_SS_OVERLAY);
    cfgScene.Enable(NK_SS_OFFSCREEN);

    NkRenderer *renderer = NkRenderer::Create(device, cfgScene);
    if (renderer == nullptr || !renderer->Initialize()) {
        std::printf("[VR-09] le renderer de la scene n'a pas pu s'initialiser\n");
        NkRenderer::Destroy(rEcran);
        NkDeviceFactory::Destroy(device);
        return 1;
    }
    renderer->SetFinalColorTarget(
        rEcran->GetTextures()->GetRHIHandle(cible->GetColorResult()));

    // Construction de la piece.
    Chambre chambre;
    chambre.Build(renderer->GetMeshSystem()->GetCube(),
                  renderer->GetMeshSystem()->GetPlane());

    // Meubles importes (glTF) : on les charge une fois, on les ajoute a la
    // piece. Les textures sont embarquees dans les .glb (Kenney / pack).
    {
        NkMeshSystem *ms = renderer->GetMeshSystem();
        auto ajouter = [&](const char *chemin, const NkVec3f &pos, const NkVec3f &teinte,
                          float rotationYDeg = 0.f) {
            NkMeshHandle h = ms->Import(chemin, true);
            if (!h.IsValid()) {
                std::printf("[VR-09] meuble introuvable : %s\n", chemin);
                return;
            }
            const NkAABB b = ms->GetBounds(h);
            NkVec3f centre = pos;
            centre.y = -b.min.y;
            chambre.AddMeuble(h, centre, b, teinte, 0.6f, rotationYDeg);
            std::printf("[VR-09] meuble charge : %s (%.2f x %.2f x %.2f)\n",
                        chemin, b.Size().x, b.Size().y, b.Size().z);
        };

        ajouter("assets/models/bed_bunk.glb", {-2.2f, 0.f, -1.0f}, {0.85f, 0.80f, 0.75f});
        ajouter("assets/models/wardrobe.glb", {2.0f, 0.f, -1.675f}, {0.70f, 0.55f, 0.40f}, 0.f);
        ajouter("assets/models/desk.glb", {-2.2f, 0.f, 1.8f}, {0.60f, 0.45f, 0.30f}, 180.f);
        ajouter("assets/models/desk.glb", {-1.47f, 0.f, 1.8f}, {0.60f, 0.45f, 0.30f}, 180.f);
        ajouter("assets/models/chair_desk.glb", {-2.2f, 0.f, 1.3f}, {0.35f, 0.35f, 0.40f}, 180.f);
        ajouter("assets/models/chair_desk.glb", {-1.47f, 0.f, 1.3f}, {0.35f, 0.35f, 0.40f}, 180.f);
        ajouter("assets/models/bookcase.glb", {2.8f, 0.f, -1.2f}, {0.55f, 0.40f, 0.25f});
        ajouter("assets/models/lamp.glb", {0.0f, 0.f, 0.0f}, {0.90f, 0.85f, 0.70f});
    }

    const int vueCapture = (int)EnvU64("VR09_VIEW", 0);

    CameraVR camera;
    if (vueCapture == 1) {
        camera.SetPosition({2.4f, 0.f, 1.3f});
        camera.AddYaw(3.14f - 0.64f);
        camera.AddPitch(-0.10f);
    } else if (vueCapture == 2) {
        camera.SetPosition({-2.4f, 0.f, 0.0f});
        camera.AddYaw(-0.64f);
        camera.AddPitch(-0.10f);
    } else if (vueCapture == 3) {
        camera.SetPosition({2.4f, 0.f, 0.0f});
        camera.AddYaw(3.14f - 0.64f);
        camera.AddPitch(-0.10f);
    } else if (vueCapture == 4) {
        camera.SetPosition({-2.4f, 0.f, -1.3f});
        camera.AddYaw(0.0f);
        camera.AddPitch(-0.35f);
    }

    const uint64 imageDeSortie = EnvU64("VR09_EXIT", 0);
    const uint64 imageDeCapture = EnvU64("VR09_SHOT", 0);

    uint64 image = 0;
    bool tourne = true;

    using clock = std::chrono::steady_clock;
    double tempsTotal = 0.0;
    uint64 nbMesures = 0;

    const float dt = 1.f / 60.f;

    while (tourne && fenetre.IsOpen()) {
        NkEvent *ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>() != nullptr) {
                tourne = false;
            }
            if (auto *ke = ev->As<NkKeyPressEvent>()) {
                if (ke->GetKey() == NkKey::NK_EQUALS) {
                    camera.SetEcartYeux(camera.GetEcartYeux() + 0.002f);
                } else if (ke->GetKey() == NkKey::NK_MINUS) {
                    camera.SetEcartYeux(camera.GetEcartYeux() - 0.002f);
                } else if (ke->GetKey() == NkKey::NK_ESCAPE) {
                    tourne = false;
                }
            }
            if (auto *me = ev->As<NkMouseMoveEvent>()) {
                if (me->IsButtonDown(NkMouseButton::NK_MB_RIGHT) ||
                    me->IsButtonDown(NkMouseButton::NK_MB_LEFT)) {
                    constexpr float sens = 0.003f;
                    camera.AddYaw(-(float)me->GetDeltaX() * sens);
                    camera.AddPitch(-(float)me->GetDeltaY() * sens);
                }
            }
        }
        if (!tourne) break;

        // Entrees.
        const auto &input = NkEvents().GetInputState();
        float avant = 0.f, droite = 0.f;
        if (input.keyboard.IsKeyPressed(NkKey::NK_W))
            avant += 1.f;
        if (input.keyboard.IsKeyPressed(NkKey::NK_S))
            avant -= 1.f;
        if (input.keyboard.IsKeyPressed(NkKey::NK_D))
            droite += 1.f;
        if (input.keyboard.IsKeyPressed(NkKey::NK_A))
            droite -= 1.f;

        // Roulis (inclinaison de la tete) : Q / E.
        if (input.keyboard.IsKeyPressed(NkKey::NK_Q))
            camera.AddRoll(-VITESSE_ROTATION * dt);
        if (input.keyboard.IsKeyPressed(NkKey::NK_E))
            camera.AddRoll(VITESSE_ROTATION * dt);
        if (input.keyboard.IsKeyPressed(NkKey::NK_UP))
            avant += 1.f;
        if (input.keyboard.IsKeyPressed(NkKey::NK_DOWN))
            avant -= 1.f;
        if (input.keyboard.IsKeyPressed(NkKey::NK_RIGHT))
            droite += 1.f;
        if (input.keyboard.IsKeyPressed(NkKey::NK_LEFT))
            droite -= 1.f;

        if (avant != 0.f || droite != 0.f) {
            const float len = std::sqrt(avant * avant + droite * droite);
            avant /= len;
            droite /= len;
            camera.Move(avant * VITESSE_MARCHE * dt,
                        droite * VITESSE_MARCHE * dt);
        }

        const auto t0 = clock::now();

        if (rEcran->BeginFrame()) {
            NkICommandBuffer *cmd = rEcran->GetCmd();
            NkRender3D *r3d = renderer->GetRender3D();

            const float aspect = 640.f / 720.f;

            for (int i = 0; i < 2; ++i) {
                const int eye = (i == 0) ? -1 : +1;

                renderer->FlushGraphRebuilds();
                r3d->ResetFrame();
                if (auto *mc = renderer->GetMaterialCollection()) {
                    mc->Upload();
                }

                NkCamera3DData cd = camera.EyeCamera(eye, aspect);

                NkSceneContext sctx;
                sctx.camera = NkCamera3D(cd);
                sctx.time = (float)image / 60.f;
                r3d->SetIBLStrength(0.35f);

                NkLightDesc soleil;
                soleil.type = NkLightType::NK_DIRECTIONAL;
                soleil.direction = { -0.5f, -1.f, -0.35f };
                soleil.color = { 1.f, 0.96f, 0.88f };
                soleil.intensity = 3.f;
                soleil.castShadow = false;
                sctx.lights.PushBack(soleil);

                r3d->BeginScene(sctx);
                chambre.Submit(r3d);

                if (auto *graph = renderer->GetRenderGraph()) {
                    graph->Execute(cmd);
                }

                // Dessine dans la moitie correspondante de la fenetre.
                const float x = (i == 0) ? 0.f : (float)(od.width / 2);
                if (auto *r2d = rEcran->GetRender2D()) {
                    r2d->DrawImage(cible->GetColorResult(),
                                   { x, 0.f, (float)(od.width / 2), (float)od.height });
                }

                // Capture de l'oeil demande.
                if (imageDeCapture != 0 && image == imageDeCapture) {
                    char chemin[128];
                    if (vueCapture <= 0) {
                        std::snprintf(chemin, sizeof(chemin), "vr09_oeil_%s.png",
                                      (i == 0) ? "gauche" : "droit");
                    } else {
                        std::snprintf(chemin, sizeof(chemin), "vr09_vue%d_oeil_%s.png",
                                      vueCapture,
                                      (i == 0) ? "gauche" : "droit");
                    }
                    const bool ok = cible->Capture(chemin);
                    std::printf("[VR-09] capture oeil %d image %llu -> %s (%s)\n",
                                eye, (unsigned long long)image, chemin,
                                ok ? "ok" : "echec");
                }
            }

            rEcran->Present();
            rEcran->EndFrame();
        }

        ++image;

        const auto t1 = clock::now();
        const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        tempsTotal += ms;
        ++nbMesures;

        if (imageDeSortie != 0 && image >= imageDeSortie) {
            tourne = false;
        }
    }

    if (nbMesures > 0) {
        std::printf("[VR-09] %llu images, temps d'image moyen = %.2f ms\n",
                    (unsigned long long)image,
                    tempsTotal / (double)nbMesures);
    }

    NkRenderer::Destroy(renderer);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    return 0;
}
