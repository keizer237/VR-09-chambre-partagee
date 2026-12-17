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
#include "NKRenderer/Tools/Text/NkTextRenderer.h"

#include "piece/CameraVR.h"
#include "piece/Chambre.h"
#include "piece/PieceDimensions.h"
#include "piece/Collision.h"
#include "NKAudio/NkAudio.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <vector>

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

    // Panneau lisible : texte 3D extrude.
    nkentseu::renderer::NkTextRenderer panneauTexte;
    panneauTexte.Init(device, rEcran->GetTextures(), rEcran->GetRender2D());
    nkentseu::renderer::NkFontHandle policePanneau = panneauTexte.GetDefaultFont();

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

        ajouter("assets/models/bed_bunk.glb", {-2.2f, 0.f, 0.0f}, {0.85f, 0.80f, 0.75f});
        ajouter("assets/models/wardrobe.glb", {2.0f, 0.f, -1.65f}, {0.70f, 0.55f, 0.40f}, 0.f);
        ajouter("assets/models/desk.glb", {-2.3f, 0.f, 1.6f}, {0.60f, 0.45f, 0.30f}, 180.f);
        ajouter("assets/models/desk.glb", {-1.4f, 0.f, 1.6f}, {0.60f, 0.45f, 0.30f}, 180.f);
        ajouter("assets/models/chair_desk.glb", {-2.3f, 0.f, 1.2f}, {0.35f, 0.35f, 0.40f}, 0.f);
        ajouter("assets/models/chair_desk.glb", {-1.4f, 0.f, 1.2f}, {0.35f, 0.35f, 0.40f}, 0.f);
        ajouter("assets/models/bookcase.glb", {3.0f, 0.f, -1.2f}, {0.55f, 0.40f, 0.25f});
        ajouter("assets/models/lamp.glb", {0.0f, 0.f, 0.0f}, {0.90f, 0.85f, 0.70f});
    }



    // Maillage du texte du panneau (extrude).
    nkentseu::renderer::NkMeshHandle maillagePanneau = panneauTexte.ExtrudeText3D(
        "VR-09", policePanneau, 0.12f, 0.03f,
        renderer->GetMeshSystem());

    // Son : initialisation du moteur audio et son de bienvenue.
    using namespace nkentseu::audio;
    AudioEngineConfig audioCfg;
    AudioEngine::Instance().Initialize(audioCfg);
    AudioSample sonBienvenue = AudioGenerator::GenerateTone(
        440.f, 0.5f, WaveformType::SINE, AUDIO_DEFAULT_SAMPLE_RATE, 0.4f);
    AudioEngine::Instance().Play(sonBienvenue);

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

    std::printf("[VR-09] commandes : WASD/fleches deplacer, souris regarder, G saisir/poser, R annuler prise, O porte, 1/2 enregistrer arrangement, 3/4 restaurer, C surface libre, Q/E roulis, +/- ecart yeux, Echap quitter\n");

    int objetTenu = -1;
    NkVec3f positionAvantPrise = {0.f, 0.f, 0.f};
    bool gWasDown = false;

    // Arrangements enregistres.
    std::vector<std::vector<NkVec3f>> slotsPos;
    std::vector<std::vector<float>> slotsRot;
    std::vector<bool> slotSaved;
    slotsPos.resize(2);
    slotsRot.resize(2);
    slotSaved.assign(2, false);

    auto viserObjet = [&](const CameraVR &cam) -> int {
        NkVec3f camPos = cam.GetPosition();
        NkVec3f fwd = cam.Forward();
        int best = -1;
        float bestCos = 0.866f; // cos 30 degres
        for (int i = 0; i < chambre.GetMeubleCount(); ++i) {
            NkVec3f c = chambre.GetMeubleWorldAABB(i).Center();
            NkVec3f to = {c.x - camPos.x, c.y - camPos.y, c.z - camPos.z};
            float dist = std::sqrt(to.x * to.x + to.y * to.y + to.z * to.z);
            if (dist < 0.5f || dist > 4.0f) continue;
            float inv = 1.f / dist;
            float cosang = (to.x * inv) * fwd.x + (to.y * inv) * fwd.y + (to.z * inv) * fwd.z;
            if (cosang > bestCos) {
                bestCos = cosang;
                best = i;
            }
        }
        return best;
    };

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
                } else if (ke->GetKey() == NkKey::NK_O) {
                    chambre.ToggleDoor();
                } else if (ke->GetKey() == NkKey::NK_NUM1) {
                    slotsPos[0].clear(); slotsRot[0].clear();
                    for (int i = 0; i < chambre.GetMeubleCount(); ++i) {
                        slotsPos[0].push_back(chambre.GetMeublePosition(i));
                        slotsRot[0].push_back(chambre.GetMeubleRotationY(i));
                    }
                    slotSaved[0] = true;
                    std::printf("[VR-09] arrangement 1 enregistre\n");
                } else if (ke->GetKey() == NkKey::NK_NUM2) {
                    slotsPos[1].clear(); slotsRot[1].clear();
                    for (int i = 0; i < chambre.GetMeubleCount(); ++i) {
                        slotsPos[1].push_back(chambre.GetMeublePosition(i));
                        slotsRot[1].push_back(chambre.GetMeubleRotationY(i));
                    }
                    slotSaved[1] = true;
                    std::printf("[VR-09] arrangement 2 enregistre\n");
                } else if (ke->GetKey() == NkKey::NK_NUM3) {
                    if (slotSaved[0]) {
                        for (int i = 0; i < chambre.GetMeubleCount(); ++i) {
                            chambre.SetMeublePosition(i, slotsPos[0][i]);
                        }
                        std::printf("[VR-09] arrangement 1 restaure\n");
                    }
                } else if (ke->GetKey() == NkKey::NK_NUM4) {
                    if (slotSaved[1]) {
                        for (int i = 0; i < chambre.GetMeubleCount(); ++i) {
                            chambre.SetMeublePosition(i, slotsPos[1][i]);
                        }
                        std::printf("[VR-09] arrangement 2 restaure\n");
                    }
                } else if (ke->GetKey() == NkKey::NK_C) {
                    auto freeSurf = [&]() -> float {
                        float used = 0.f;
                        for (int i = 0; i < chambre.GetMeubleCount(); ++i) {
                            nkentseu::renderer::NkAABB a = chambre.GetMeubleWorldAABB(i);
                            used += (a.max.x - a.min.x) * (a.max.z - a.min.z);
                        }
                        return PIECE_LONGUEUR * PIECE_LARGEUR - used;
                    };
                    std::printf("[VR-09] surface libre actuelle = %.2f m2\n", freeSurf());
                    if (slotSaved[0]) {
                        // calculer pour slot0 sans appliquer : approx a partir des aabb sauvegardees impossible sans positions courantes; on indique juste que sauvegarde existe
                        std::printf("[VR-09] arrangement 1 sauvegarde\n");
                    }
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
            NkVec3f avantPos = camera.GetPosition();
            camera.Move(avant * VITESSE_MARCHE * dt,
                        droite * VITESSE_MARCHE * dt);
            // Pas de deplacement a travers les meubles : on annule si on
            // entre dans l'emprise au sol d'un meuble.
            NkVec3f np = camera.GetPosition();
            bool bloque = false;
            for (int i = 0; i < chambre.GetMeubleCount(); ++i) {
                nkentseu::renderer::NkAABB a = chambre.GetMeubleWorldAABB(i);
                if (np.x >= a.min.x - 0.25f && np.x <= a.max.x + 0.25f &&
                    np.z >= a.min.z - 0.25f && np.z <= a.max.z + 0.25f) {
                    bloque = true;
                    break;
                }
            }
            if (bloque) {
                camera.SetPosition(avantPos);
            }
        }

        // Saisie / pose d'un meuble vise (touche G).
        {
            bool gNow = input.keyboard.IsKeyPressed(NkKey::NK_G);
            if (gNow && !gWasDown) {
                if (objetTenu < 0) {
                    int idx = viserObjet(camera);
                    if (idx >= 0) {
                        objetTenu = idx;
                        positionAvantPrise = chambre.GetMeublePosition(idx);
                        std::printf("[VR-09] meuble %d saisi\n", idx);
                    }
                } else {
                    NkVec3f pos = chambre.GetMeublePosition(objetTenu);
                    bool ok = chambre.IsMeublePositionValid(objetTenu, pos);
                    if (!ok) {
                        chambre.SetMeublePosition(objetTenu, positionAvantPrise);
                        std::printf("[VR-09] pose refusee, meuble replace\n");
                    } else {
                        std::printf("[VR-09] meuble %d pose\n", objetTenu);
                    }
                    objetTenu = -1;
                }
            }
            gWasDown = gNow;

            // Annulation de la prise (touche R) : on remet le meuble a sa place.
            if (objetTenu >= 0 && input.keyboard.IsKeyPressed(NkKey::NK_R)) {
                chambre.SetMeublePosition(objetTenu, positionAvantPrise);
                std::printf("[VR-09] prise annulee, meuble %d replace\n", objetTenu);
                objetTenu = -1;
            }

            // Pendant la prise, le meuble suit la camera de facon fluide.
            if (objetTenu >= 0) {
                NkVec3f camPos = camera.GetPosition();
                NkVec3f fwd = camera.Forward();
                float fx = fwd.x, fz = fwd.z;
                float flen = std::sqrt(fx * fx + fz * fz);
                if (flen > 1e-4f) {
                    fx /= flen;
                    fz /= flen;
                }
                const float dist = 1.3f;
                NkVec3f desired = {camPos.x + fx * dist,
                                   positionAvantPrise.y,
                                   camPos.z + fz * dist};
                desired = chambre.ClampMeubleToRoom(objetTenu, desired);

                NkVec3f cur = chambre.GetMeublePosition(objetTenu);
                // Suivi souple : on ne teleporte pas, on rapproche.
                NkVec3f next = {cur.x + (desired.x - cur.x) * 0.25f,
                                cur.y,
                                cur.z + (desired.z - cur.z) * 0.25f};

                bool ok = chambre.IsMeublePositionValid(objetTenu, next);
                if (ok) {
                    chambre.SetMeublePosition(objetTenu, next);
                }
                // Si invalide on garde la derniere position valide (pas de saut).
            }
        }

        chambre.UpdateDoors(dt);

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

                // Panneau lisible sur le mur nord.
                {
                    NkDrawCall3D pan;
                    pan.mesh = renderer->GetMeshSystem()->GetCube();
                    pan.transform = NkMat4f::Translate({0.f, 1.5f, -1.95f}) *
                                    NkMat4f::Scale({1.2f, 0.6f, 0.05f});
                    pan.aabb = {{-0.6f, 1.2f, -1.975f},
                                {0.6f, 1.8f, -1.925f}};
                    pan.tint = {0.9f, 0.9f, 0.85f};
                    pan.metallic = 0.f;
                    pan.roughness = 0.8f;
                    r3d->Submit(pan);
                }
                if (maillagePanneau.IsValid()) {
                    NkDrawCall3D txt;
                    txt.mesh = maillagePanneau;
                    txt.transform = NkMat4f::Translate({-0.5f, 1.55f, -1.89f});
                    txt.tint = {0.15f, 0.15f, 0.2f};
                    txt.metallic = 0.f;
                    txt.roughness = 0.5f;
                    r3d->Submit(txt);
                }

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
