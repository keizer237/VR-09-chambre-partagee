#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkMouseEvent.h"
#include "NKEvent/NkEventDispatcher.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Mesh/NkGLTFLoader.h"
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
#include <string>
#include <cctype>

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

    // Choix du backend graphique par une simple donnee (variable d'environnement
    // VR09_BACKEND) : vulkan, dx12, dx11, opengl, software ou auto (defaut).
    NkIDevice *device = nullptr;
    const char *backendDemande = getenv("VR09_BACKEND");
    if (backendDemande != nullptr && *backendDemande != '\0') {
        nkentseu::NkGraphicsApi api = nkentseu::NkGraphicsApi::NK_GFX_API_NONE;
        std::string nom = backendDemande;
        for (char &c : nom) c = (char)std::tolower((unsigned char)c);
        if (nom == "vulkan") api = nkentseu::NkGraphicsApi::NK_GFX_API_VULKAN;
        else if (nom == "dx12" || nom == "directx12") api = nkentseu::NkGraphicsApi::NK_GFX_API_DX12;
        else if (nom == "dx11" || nom == "directx11") api = nkentseu::NkGraphicsApi::NK_GFX_API_DX11;
        else if (nom == "opengl") api = nkentseu::NkGraphicsApi::NK_GFX_API_OPENGL;
        else if (nom == "software") api = nkentseu::NkGraphicsApi::NK_GFX_API_SOFTWARE;
        else if (nom == "auto") api = nkentseu::NkGraphicsApi::NK_GFX_API_AUTO;
        if (api != nkentseu::NkGraphicsApi::NK_GFX_API_NONE &&
            NkDeviceFactory::IsApiSupported(api)) {
            devInit.api = api;
            device = NkDeviceFactory::CreateForApi(api, devInit);
            if (device != nullptr)
                std::printf("[VR-09] backend demande : %s\n", backendDemande);
        }
    }
    if (device == nullptr) {
        device = NkDeviceFactory::CreateAutoDetect(devInit);
    }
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

    // Meubles importes (glTF) : chargement via LoadGLTF pour conserver les
    // materiaux et textures originaux (Import() ignore les materiaux en MVP).
    {
        NkMeshSystem *ms = renderer->GetMeshSystem();
        NkMaterialSystem *mats = renderer->GetMaterials();
        NkTextureLibrary *texLib = renderer->GetTextures();

        auto chargerTexture = [&](const NkGLTFImage &img, bool srgb) -> NkTexHandle {
            if (!img.valid || !img.decoded.Pixels()) return {};
            NkTextureCreateDesc desc;
            desc.pixels = img.decoded.Pixels();
            desc.width = (uint32)img.decoded.Width();
            desc.height = (uint32)img.decoded.Height();
            desc.srgb = srgb;
            desc.genMips = true;
            return texLib->Create(desc);
        };

        auto ajouter = [&](const char *chemin, const NkVec3f &pos, const NkVec3f &teinte,
                          float rotationYDeg = 0.f, float scale = 1.f) {
            NkGLTFMeshData data;
            if (!nkentseu::renderer::LoadGLTF(chemin, data)) {
                std::printf("[VR-09] meuble introuvable : %s\n", chemin);
                return;
            }

            // Textures decodees (une par image glTF).
            NkVector<NkTexHandle> textures;
            textures.Resize(data.images.Size());
            for (usize i = 0; i < data.images.Size(); ++i) {
                textures[i] = chargerTexture(data.images[i], true);
            }

            // Instances de materiau, une par materiau glTF (mise en cache).
            NkVector<NkMatInstHandle> matInstances;
            matInstances.Resize(data.materials.Size());
            for (usize mi = 0; mi < data.materials.Size(); ++mi) {
                const NkGLTFMaterial &gm = data.materials[mi];
                NkMaterialInstance *inst = mats->CreateInstance(mats->DefaultPBR());
                if (!inst) { matInstances[mi] = {}; continue; }
                inst->SetAlbedo({gm.baseColorFactor.x, gm.baseColorFactor.y, gm.baseColorFactor.z},
                                gm.baseColorFactor.w);
                inst->SetMetallic(gm.metallicFactor);
                inst->SetRoughness(gm.roughnessFactor);
                inst->SetEmissive({gm.emissiveFactor.x, gm.emissiveFactor.y, gm.emissiveFactor.z},
                                  gm.emissiveStrength);
                if (gm.baseColorImage >= 0 && gm.baseColorImage < (int32)data.images.Size()) {
                    NkTexHandle t = textures[(usize)gm.baseColorImage];
                    if (t.IsValid()) inst->SetAlbedoMap(t);
                }
                if (gm.metallicRoughnessImage >= 0 && gm.metallicRoughnessImage < (int32)data.images.Size()) {
                    NkTexHandle t = textures[(usize)gm.metallicRoughnessImage];
                    if (t.IsValid()) inst->SetORMMap(t);
                }
                if (gm.normalImage >= 0 && gm.normalImage < (int32)data.images.Size()) {
                    NkTexHandle t = textures[(usize)gm.normalImage];
                    if (t.IsValid()) inst->SetNormalMap(t, gm.normalScale);
                }
                if (gm.emissiveImage >= 0 && gm.emissiveImage < (int32)data.images.Size()) {
                    NkTexHandle t = textures[(usize)gm.emissiveImage];
                    if (t.IsValid()) inst->SetEmissiveMap(t);
                }
                matInstances[mi] = inst->GetHandle();
            }

            // Maillage combine (pour les collisions et l'AABB).
            NkMeshDesc combined;
            combined.layout = nkentseu::renderer::NkVertexLayout::Default3D();
            combined.vertices = data.vertices.Data();
            combined.vertexCount = (uint32)data.vertices.Size();
            combined.indices = data.indices.Data();
            combined.indexCount = (uint32)data.indices.Size();
            combined.bounds = data.bounds;
            for (usize s = 0; s < data.subMeshes.Size(); ++s) {
                NkSubMesh sm = data.subMeshes[s];
                combined.subMeshes.PushBack(sm);
            }
            NkMeshHandle hCombined = ms->Create(combined);

            // Sous-maillages individuels avec leur materiau.
            NkVector<Chambre::MeublePart> parts;
            for (usize s = 0; s < data.subMeshes.Size(); ++s) {
                const NkSubMesh &sm = data.subMeshes[s];
                if (sm.indexCount == 0) continue;
                // Le tiroir du bureau est anime separement (cube glissant) : on ne
                // rend pas sa geometrie statique pour eviter le doublon visuel.
                if (sm.name == "Mesh drawer") continue;
                // indices de ce sous-maillage
                uint32 minIdx = 0xFFFFFFFFu, maxIdx = 0;
                for (uint32 k = 0; k < sm.indexCount; ++k) {
                    uint32 idx = data.indices[sm.firstIndex + k];
                    if (idx < minIdx) minIdx = idx;
                    if (idx > maxIdx) maxIdx = idx;
                }
                uint32 vCount = maxIdx - minIdx + 1;
                uint32 vBase = sm.baseVertex + minIdx;

                NkVector<NkVertex3D> verts;
                verts.Resize(vCount);
                for (uint32 v = 0; v < vCount; ++v) {
                    verts[v] = data.vertices[vBase + v];
                }
                NkVector<uint32> idxs;
                idxs.Resize(sm.indexCount);
                for (uint32 k = 0; k < sm.indexCount; ++k) {
                    idxs[k] = data.indices[sm.firstIndex + k] - minIdx;
                }

                NkMeshDesc desc;
                desc.layout = nkentseu::renderer::NkVertexLayout::Default3D();
                desc.vertices = verts.Data();
                desc.vertexCount = vCount;
                desc.indices = idxs.Data();
                desc.indexCount = (uint32)idxs.Size();
                desc.bounds = sm.bounds;
                NkMeshHandle partMesh = ms->Create(desc);

                Chambre::MeublePart part;
                part.mesh = partMesh;
                int32 matIdx = (s < data.subMeshMaterial.Size()) ? data.subMeshMaterial[s] : -1;
                if (matIdx >= 0 && matIdx < (int32)matInstances.Size()) {
                    part.material = matInstances[(usize)matIdx];
                    const NkGLTFMaterial &gm = data.materials[(usize)matIdx];
                    part.metallic = gm.metallicFactor;
                    part.roughness = gm.roughnessFactor;
                    if (gm.baseColorImage >= 0) {
                        // Texture presente : la couleur vient de la texture,
                        // le tint reste blanc pour ne pas la teinter.
                        part.tint = {1.f, 1.f, 1.f};
                    } else {
                        // Pas de texture : la couleur vient du facteur d'albedo,
                        // posee via dc.tint (seul canal lu en raster PBR).
                        part.tint = {gm.baseColorFactor.x, gm.baseColorFactor.y, gm.baseColorFactor.z};
                    }
                }
                parts.PushBack(part);
            }

            const NkAABB b = data.bounds;
            std::printf("[VR-09] meuble charge : %s (%.2f x %.2f x %.2f) submeshes=%u materials=%u\n",
                        chemin, b.Size().x * scale, b.Size().y * scale, b.Size().z * scale,
                        (uint32)data.subMeshes.Size(), (uint32)data.materials.Size());

            NkVec3f centre = pos;
            centre.y = -b.min.y * scale;
            chambre.AddMeuble(hCombined, centre, b, teinte, 0.6f, rotationYDeg, 0.f, scale, parts);
        };

        ajouter("assets/models/bed_bunk.glb", {-2.6f, 0.f, -1.4f}, {1.f, 1.f, 1.f}, 0.f, 1.0f);
        ajouter("assets/models/wardrobe.glb", {2.0f, 0.f, -1.65f}, {1.f, 1.f, 1.f}, 0.f);
        ajouter("assets/models/desk.glb", {-2.6f, 0.f, 1.6f}, {1.f, 1.f, 1.f}, 180.f, 1.6f);
        ajouter("assets/models/desk.glb", {-1.0f, 0.f, 1.6f}, {1.f, 1.f, 1.f}, 180.f, 1.6f);
        ajouter("assets/models/chair_desk.glb", {-2.6f, 0.f, 0.7f}, {1.f, 1.f, 1.f}, 0.f, 1.6f);
        ajouter("assets/models/chair_desk.glb", {-1.0f, 0.f, 0.7f}, {1.f, 1.f, 1.f}, 0.f, 1.6f);
        ajouter("assets/models/bookcase.glb", {3.0f, 0.f, -1.2f}, {1.f, 1.f, 1.f});
        ajouter("assets/models/lamp.glb", {2.0f, 0.f, 1.0f}, {1.f, 1.f, 1.f});

        // Fenetre coulissante (modele importe) placee a l'emplacement de la fenetre.
        {
            const char *chemin = "assets/models/sliding_window.glb";
            NkGLTFMeshData data;
            if (nkentseu::renderer::LoadGLTF(chemin, data)) {
                NkVector<NkTexHandle> textures;
                textures.Resize(data.images.Size());
                for (usize i = 0; i < data.images.Size(); ++i) textures[i] = chargerTexture(data.images[i], true);

                NkMatInstHandle matHandle = {};
                float metallic = 0.f, roughness = 0.6f;
                NkVec3f tint = {1.f, 1.f, 1.f};
                if (data.materials.Size() > 0) {
                    const NkGLTFMaterial &gm = data.materials[0];
                    NkMaterialInstance *inst = mats->CreateInstance(mats->DefaultPBR());
                    if (inst) {
                        inst->SetAlbedo({gm.baseColorFactor.x, gm.baseColorFactor.y, gm.baseColorFactor.z}, gm.baseColorFactor.w);
                        inst->SetMetallic(gm.metallicFactor);
                        inst->SetRoughness(gm.roughnessFactor);
                        inst->SetEmissive({gm.emissiveFactor.x, gm.emissiveFactor.y, gm.emissiveFactor.z}, gm.emissiveStrength);
                        if (gm.baseColorImage >= 0 && gm.baseColorImage < (int32)data.images.Size()) {
                            NkTexHandle t = textures[(usize)gm.baseColorImage];
                            if (t.IsValid()) inst->SetAlbedoMap(t);
                        }
                        matHandle = inst->GetHandle();
                        metallic = gm.metallicFactor;
                        roughness = gm.roughnessFactor;
                        if (gm.baseColorImage < 0) {
                            tint = {gm.baseColorFactor.x, gm.baseColorFactor.y, gm.baseColorFactor.z};
                        }
                    }
                }

                NkMeshDesc combined;
                combined.layout = nkentseu::renderer::NkVertexLayout::Default3D();
                combined.vertices = data.vertices.Data();
                combined.vertexCount = (uint32)data.vertices.Size();
                combined.indices = data.indices.Data();
                combined.indexCount = (uint32)data.indices.Size();
                combined.bounds = data.bounds;
                NkMeshHandle hMesh = ms->Create(combined);

                const NkAABB b = data.bounds;
                // Remplir la hauteur de l'ouverture (la fenetre est plus large
                // que haute dans le modele).
                float scale = FENETRE_HAUTEUR / b.Size().y;
                if (scale > 1.0f) scale = 1.0f;
                NkVec3f centre = {PIECE_LONGUEUR * 0.5f + 0.02f, FENETRE_APPUI, FENETRE_CENTRE_Z};
                std::printf("[VR-09] fenetre coulissante chargee : %s (%.2f x %.2f) scale=%.3f\n",
                            chemin, b.Size().x * scale, b.Size().y * scale, scale);
                chambre.AddSlidingWindow(hMesh, centre, b, tint, 90.f, scale, matHandle, metallic, roughness);
            } else {
                std::printf("[VR-09] fenetre coulissante introuvable : %s\n", chemin);
            }
        }
    }



    // Restauration des positions sauvegardees (si le fichier existe).
    {
        const char *cheminPositions = "meubles_positions.txt";
        FILE *f = std::fopen(cheminPositions, "r");
        if (f != nullptr) {
            int count = 0;
            if (std::fscanf(f, "%d", &count) == 1 && count == chambre.GetMeubleCount()) {
                for (int i = 0; i < count; ++i) {
                    float x, y, z, ry, rz;
                    if (std::fscanf(f, "%f %f %f %f %f", &x, &y, &z, &ry, &rz) == 5) {
                        NkVec3f p = {x, y, z};
                        p = chambre.ClampMeubleToRoom(i, p);
                        if (chambre.IsMeublePositionValid(i, p))
                            chambre.SetMeublePosition(i, p);
                        chambre.SetMeubleRotationY(i, ry);
                        chambre.SetMeubleRotationZ(i, rz);
                    }
                }
                std::printf("[VR-09] positions restaurees depuis %s\n", cheminPositions);
            }
            std::fclose(f);
        }
    }

    // Maillage du texte du panneau (extrude).
    // Message utile pour la personne servie (lecture a ~1,5 m).
    // Hauteur de lettre 0,06 m : a 1,5 m, angle = atan(0,06/1,5) = 2,3 deg,
    // au-dessus du minimum de lecture (0,5 deg, acuite 20/20).
    nkentseu::renderer::NkMeshHandle maillagePanneau = panneauTexte.ExtrudeText3D(
        "DEPLACE LES MEUBLES", policePanneau, 0.06f, 0.03f,
        renderer->GetMeshSystem());

    // Son : initialisation du moteur audio et son de bienvenue.
    using namespace nkentseu::audio;
    AudioEngineConfig audioCfg;
    AudioEngine::Instance().Initialize(audioCfg);
    AudioSample sonBienvenue = AudioGenerator::GenerateTone(
        440.f, 0.5f, WaveformType::SINE, AUDIO_DEFAULT_SAMPLE_RATE, 0.4f);
    AudioHandle hBienvenue = AudioEngine::Instance().Play(sonBienvenue);
    // Son de bienvenue place sur le panneau (mur nord).
    AudioEngine::Instance().SetSourcePosition(hBienvenue, 0.f, 1.5f, -1.95f);
    AudioEngine::Instance().SetSourcePositional(hBienvenue, true);
    AudioEngine::Instance().SetSourceMinDistance(hBienvenue, 1.0f);
    AudioEngine::Instance().SetSourceMaxDistance(hBienvenue, 12.0f);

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

    std::printf("[VR-09] commandes : WASD/fleches deplacer, souris regarder, G saisir/poser, R annuler prise, H valider/sauvegarder positions, O porte, T tiroir, F/U fenetre coulissante, P prediction de pose, 1/2 enregistrer arrangement, 3/4 restaurer, C surface libre, Q/E roulis, +/- ecart yeux, Tab selectionner meuble, I/J/K/L deplacer selection, Z/X rotation meuble (axe Z), Echap quitter. Manette : stick gauche deplacer, stick droit regarder, A saisir/poser, B annuler, X porte, Y surface, LB/RB selection\n");

    int objetTenu = -1;
    NkVec3f positionAvantPrise = {0.f, 0.f, 0.f};
    bool gWasDown = false;

    // Etat des fleches directionnelles, maintenu par les evenements clavier
    // (plus fiable que le polling pour ces touches sur certaines plateformes).
    bool flecheHaut = false;
    bool flecheBas = false;
    bool flecheGauche = false;
    bool flecheDroite = false;
    bool toucheW = false;
    bool toucheS = false;
    bool toucheA = false;
    bool toucheD = false;

    // Selection d'un meuble (pour le deplacement par objet).
    int selection = -1;
    bool tabWasDown = false;
    bool rWasDown = false;
    bool oWasDown = false;
    bool tWasDown = false;
    bool fWasDown = false;
    bool uWasDown = false;
    bool pWasDown = false;
    NkVec3f prevCamPos = camera.GetPosition();
    NkVec3f camVelocity = {0.f, 0.f, 0.f};

    // Etats precedents des boutons de manette (detection de front montant).
    bool gpGrabWasDown = false;
    bool gpCancelWasDown = false;
    bool gpDoorWasDown = false;
    bool gpSurfaceWasDown = false;
    bool gpNextSelWasDown = false;
    bool gpPrevSelWasDown = false;

    // Arrangements enregistres.
    std::vector<std::vector<NkVec3f>> slotsPos;
    std::vector<std::vector<float>> slotsRot;
    std::vector<bool> slotSaved;
    slotsPos.resize(2);
    slotsRot.resize(2);
    slotSaved.assign(2, false);

    const char *cheminPositions = "meubles_positions.txt";
    auto sauverPositions = [&]() {
        FILE *f = std::fopen(cheminPositions, "w");
        if (f == nullptr) return;
        std::fprintf(f, "%d\n", chambre.GetMeubleCount());
        for (int i = 0; i < chambre.GetMeubleCount(); ++i) {
            NkVec3f p = chambre.GetMeublePosition(i);
            std::fprintf(f, "%.6f %.6f %.6f %.6f %.6f\n", p.x, p.y, p.z,
                         chambre.GetMeubleRotationY(i), chambre.GetMeubleRotationZ(i));
        }
        std::fclose(f);
        std::printf("[VR-09] positions sauvegardees (%s)\n", cheminPositions);
    };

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

    auto viserObjetSouris = [&](const CameraVR &cam) -> int {
        int mx = NkInput.MouseX();
        int my = NkInput.MouseY();
        int eyeWidth = od.width / 2;
        int eye = (mx < eyeWidth) ? -1 : +1;
        int localX = (eye == -1) ? mx : (mx - eyeWidth);
        int localY = my;
        if (localX < 0 || localX >= eyeWidth || localY < 0 || localY >= od.height)
            return -1;

        const float aspect = (float)eyeWidth / (float)od.height;
        const float tanHalfFovY = std::tan(vr09::FOV_Y * 3.14159265f / 180.f * 0.5f);
        const float tanHalfFovX = aspect * tanHalfFovY;

        const NkVec3f pos = cam.GetPosition() + cam.Right() * (cam.GetEcartYeux() * 0.5f * (float)eye);
        const NkVec3f fwd = cam.Forward();
        const NkVec3f right = cam.Right();
        const NkVec3f up = cam.Up();

        int best = -1;
        float bestDist = 60.f; // pixels
        for (int i = 0; i < chambre.GetMeubleCount(); ++i) {
            NkVec3f c = chambre.GetMeubleWorldAABB(i).Center();
            NkVec3f v = {c.x - pos.x, c.y - pos.y, c.z - pos.z};
            float zc = v.x * fwd.x + v.y * fwd.y + v.z * fwd.z;
            if (zc <= 0.1f) continue;
            float xc = v.x * right.x + v.y * right.y + v.z * right.z;
            float yc = v.x * up.x + v.y * up.y + v.z * up.z;
            float ndcX = xc / (zc * tanHalfFovX);
            float ndcY = yc / (zc * tanHalfFovY);
            float sx = (ndcX * 0.5f + 0.5f) * (float)eyeWidth;
            float sy = (1.f - (ndcY * 0.5f + 0.5f)) * (float)od.height;
            float dx = sx - (float)localX;
            float dy = sy - (float)localY;
            float d = std::sqrt(dx * dx + dy * dy);
            if (d < bestDist) {
                bestDist = d;
                best = i;
            }
        }
        return best;
    };

    auto viserArticule = [&](const CameraVR &cam) -> int {
        // Retourne un indice combine : 0..D-1 = tiroir, D..D+C-1 = porte
        // d'armoire. -1 si aucun sous le curseur.
        int mx = NkInput.MouseX();
        int my = NkInput.MouseY();
        int eyeWidth = od.width / 2;
        int eye = (mx < eyeWidth) ? -1 : +1;
        int localX = (eye == -1) ? mx : (mx - eyeWidth);
        int localY = my;
        if (localX < 0 || localX >= eyeWidth || localY < 0 || localY >= od.height)
            return -1;

        const float aspect = (float)eyeWidth / (float)od.height;
        const float tanHalfFovY = std::tan(vr09::FOV_Y * 3.14159265f / 180.f * 0.5f);
        const float tanHalfFovX = aspect * tanHalfFovY;

        const NkVec3f pos = cam.GetPosition() + cam.Right() * (cam.GetEcartYeux() * 0.5f * (float)eye);
        const NkVec3f fwd = cam.Forward();
        const NkVec3f right = cam.Right();
        const NkVec3f up = cam.Up();

        int D = chambre.GetDrawerCount();
        int C = chambre.GetCabinetDoorCount();
        int best = -1;
        float bestDist = 80.f;
        // Tiroirs
        for (int i = 0; i < D; ++i) {
            NkVec3f c = chambre.GetDrawerWorldAABB(i).Center();
            NkVec3f v = {c.x - pos.x, c.y - pos.y, c.z - pos.z};
            float zc = v.x * fwd.x + v.y * fwd.y + v.z * fwd.z;
            if (zc <= 0.1f) continue;
            float xc = v.x * right.x + v.y * right.y + v.z * right.z;
            float yc = v.x * up.x + v.y * up.y + v.z * up.z;
            float ndcX = xc / (zc * tanHalfFovX);
            float ndcY = yc / (zc * tanHalfFovY);
            float sx = (ndcX * 0.5f + 0.5f) * (float)eyeWidth;
            float sy = (1.f - (ndcY * 0.5f + 0.5f)) * (float)od.height;
            float dx = sx - (float)localX;
            float dy = sy - (float)localY;
            float d = std::sqrt(dx * dx + dy * dy);
            if (d < bestDist) { bestDist = d; best = i; }
        }
        // Portes d'armoire
        for (int i = 0; i < C; ++i) {
            NkVec3f c = chambre.GetCabinetDoorWorldAABB(i).Center();
            NkVec3f v = {c.x - pos.x, c.y - pos.y, c.z - pos.z};
            float zc = v.x * fwd.x + v.y * fwd.y + v.z * fwd.z;
            if (zc <= 0.1f) continue;
            float xc = v.x * right.x + v.y * right.y + v.z * right.z;
            float yc = v.x * up.x + v.y * up.y + v.z * up.z;
            float ndcX = xc / (zc * tanHalfFovX);
            float ndcY = yc / (zc * tanHalfFovY);
            float sx = (ndcX * 0.5f + 0.5f) * (float)eyeWidth;
            float sy = (1.f - (ndcY * 0.5f + 0.5f)) * (float)od.height;
            float dx = sx - (float)localX;
            float dy = sy - (float)localY;
            float dd = std::sqrt(dx * dx + dy * dy);
            if (dd < bestDist) { bestDist = dd; best = D + i; }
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
            if (auto *ke = ev->As<NkKeyPressEvent>()) {
                const NkKey k = ke->GetKey();
                if (k == NkKey::NK_UP) flecheHaut = true;
                else if (k == NkKey::NK_DOWN) flecheBas = true;
                else if (k == NkKey::NK_LEFT) flecheGauche = true;
                else if (k == NkKey::NK_RIGHT) flecheDroite = true;
                else if (k == NkKey::NK_W) toucheW = true;
                else if (k == NkKey::NK_S) toucheS = true;
                else if (k == NkKey::NK_A) toucheA = true;
                else if (k == NkKey::NK_D) toucheD = true;
            }
            if (auto *re = ev->As<NkKeyReleaseEvent>()) {
                const NkKey k = re->GetKey();
                if (k == NkKey::NK_UP) flecheHaut = false;
                else if (k == NkKey::NK_DOWN) flecheBas = false;
                else if (k == NkKey::NK_LEFT) flecheGauche = false;
                else if (k == NkKey::NK_RIGHT) flecheDroite = false;
                else if (k == NkKey::NK_W) toucheW = false;
                else if (k == NkKey::NK_S) toucheS = false;
                else if (k == NkKey::NK_A) toucheA = false;
                else if (k == NkKey::NK_D) toucheD = false;
            }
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
                } else if (ke->GetKey() == NkKey::NK_H) {
                    if (objetTenu >= 0) {
                        NkVec3f pos = chambre.GetMeublePosition(objetTenu);
                        bool ok = chambre.IsMeublePositionValid(objetTenu, pos);
                        if (!ok) {
                            chambre.SetMeublePosition(objetTenu, positionAvantPrise);
                            std::printf("[VR-09] pose refusee, meuble replace\n");
                        } else {
                            std::printf("[VR-09] meuble %d valide\n", objetTenu);
                        }
                        objetTenu = -1;
                    }
                    sauverPositions();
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

        // Pompe les manettes (filaire et sans fil) une fois par image.
        NkGamepads().PollGamepads();

        // Entrees.
        const auto &input = NkEvents().GetInputState();
        float avant = 0.f, droite = 0.f;
        if (input.keyboard.IsKeyPressed(NkKey::NK_W) || toucheW)
            avant += 1.f;
        if (input.keyboard.IsKeyPressed(NkKey::NK_S) || toucheS)
            avant -= 1.f;
        if (input.keyboard.IsKeyPressed(NkKey::NK_D) || toucheD)
            droite += 1.f;
        if (input.keyboard.IsKeyPressed(NkKey::NK_A) || toucheA)
            droite -= 1.f;

        // Roulis (inclinaison de la tete) : Q / E.
        if (input.keyboard.IsKeyPressed(NkKey::NK_Q))
            camera.AddRoll(-VITESSE_ROTATION * dt);
        if (input.keyboard.IsKeyPressed(NkKey::NK_E))
            camera.AddRoll(VITESSE_ROTATION * dt);
        if (input.keyboard.IsKeyPressed(NkKey::NK_UP) || flecheHaut)
            avant += 1.f;
        if (input.keyboard.IsKeyPressed(NkKey::NK_DOWN) || flecheBas)
            avant -= 1.f;
        if (input.keyboard.IsKeyPressed(NkKey::NK_RIGHT) || flecheDroite)
            droite += 1.f;
        if (input.keyboard.IsKeyPressed(NkKey::NK_LEFT) || flecheGauche)
            droite -= 1.f;

        // --- Manette (filaire ou sans fil) : stick gauche + croix directionnelle.
        //     Le kit gere XInput (Xbox) et DirectInput HID (generique),
        //     donc les manettes avec fil et sans fil sont prises en charge.
        float gpYaw = 0.f, gpPitch = 0.f;
        bool gpGrab = false, gpCancel = false, gpDoor = false, gpSurface = false;
        bool gpNextSel = false, gpPrevSel = false;
        if (NkGamepads().GetConnectedCount() > 0) {
            avant += NkGamepads().GetAxis(0, NkGamepadAxis::NK_GP_AXIS_LY);
            droite += NkGamepads().GetAxis(0, NkGamepadAxis::NK_GP_AXIS_LX);
            avant += NkGamepads().GetAxis(0, NkGamepadAxis::NK_GP_AXIS_DPAD_Y);
            droite += NkGamepads().GetAxis(0, NkGamepadAxis::NK_GP_AXIS_DPAD_X);
            gpYaw = NkGamepads().GetAxis(0, NkGamepadAxis::NK_GP_AXIS_RX);
            gpPitch = NkGamepads().GetAxis(0, NkGamepadAxis::NK_GP_AXIS_RY);
            gpGrab = NkGamepads().IsButtonDown(0, NkGamepadButton::NK_GP_SOUTH);
            gpCancel = NkGamepads().IsButtonDown(0, NkGamepadButton::NK_GP_EAST);
            gpDoor = NkGamepads().IsButtonDown(0, NkGamepadButton::NK_GP_WEST);
            gpSurface = NkGamepads().IsButtonDown(0, NkGamepadButton::NK_GP_NORTH);
            gpNextSel = NkGamepads().IsButtonDown(0, NkGamepadButton::NK_GP_RB);
            gpPrevSel = NkGamepads().IsButtonDown(0, NkGamepadButton::NK_GP_LB);
        }

        // Regard avec le stick droit de la manette.
        if (std::fabs(gpYaw) > 0.001f || std::fabs(gpPitch) > 0.001f) {
            camera.AddYaw(-gpYaw * VITESSE_ROTATION * dt * 2.0f);
            camera.AddPitch(-gpPitch * VITESSE_ROTATION * dt * 2.0f);
        }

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
                bool npDans = (np.x >= a.min.x - 0.10f && np.x <= a.max.x + 0.10f &&
                               np.z >= a.min.z - 0.10f && np.z <= a.max.z + 0.10f);
                bool avantDans = (avantPos.x >= a.min.x - 0.10f && avantPos.x <= a.max.x + 0.10f &&
                                  avantPos.z >= a.min.z - 0.10f && avantPos.z <= a.max.z + 0.10f);
                // On bloque seulement si on ENTRE dans la zone d'un meuble.
                // Si on y est deja (ex. depart sur un meuble), on autorise
                // la sortie pour ne pas rester bloque.
                if (npDans && !avantDans) {
                    bloque = true;
                    break;
                }
            }
            if (bloque) {
                camera.SetPosition(avantPos);
            }
        }

        // Prediction de pose : on estime la velocite de la tete et on
        // anticipe la position d'un pas pour le rendu, si activee.
        {
            NkVec3f cur = camera.GetPosition();
            camVelocity = {(cur.x - prevCamPos.x) / dt,
                           (cur.y - prevCamPos.y) / dt,
                           (cur.z - prevCamPos.z) / dt};
            prevCamPos = cur;
            // L'ecoute suit la tete (camera) pour la spatialisation 3D.
            {
                using namespace nkentseu::audio;
                NkVec3f p = camera.GetPosition();
                NkVec3f f = camera.Forward();
                NkVec3f u = camera.Up();
                AudioEngine::Instance().SetListenerPosition(p.x, p.y, p.z);
                AudioEngine::Instance().SetListenerOrientation(f.x, f.y, f.z, u.x, u.y, u.z);
            }
            if (camera.IsPosePredictionEnabled()) {
                NkVec3f pred = {cur.x + camVelocity.x * dt,
                                cur.y + camVelocity.y * dt,
                                cur.z + camVelocity.z * dt};
                camera.SetPredictedPosition(pred);
            }
        }

        // Selection d'un meuble (touche Tab / manette LB-RB) : on choisit
        // l'objet vise ou on parcourt la liste.
        {
            bool tabNow = input.keyboard.IsKeyPressed(NkKey::NK_TAB);
            if (tabNow && !tabWasDown) {
                int idx = viserObjetSouris(camera);
                if (idx < 0) idx = viserObjet(camera);
                if (idx >= 0) {
                    selection = idx;
                    std::printf("[VR-09] meuble %d selectionne\n", idx);
                } else if (chambre.GetMeubleCount() > 0) {
                    selection = (selection + 1 + chambre.GetMeubleCount()) % chambre.GetMeubleCount();
                    std::printf("[VR-09] meuble %d selectionne\n", selection);
                }
            }
            tabWasDown = tabNow;

            // Navigation de selection avec la manette.
            if (gpNextSel && !gpNextSelWasDown && chambre.GetMeubleCount() > 0) {
                selection = (selection + 1 + chambre.GetMeubleCount()) % chambre.GetMeubleCount();
                if (selection < 0) selection = 0;
                std::printf("[VR-09] meuble %d selectionne\n", selection);
            }
            if (gpPrevSel && !gpPrevSelWasDown && chambre.GetMeubleCount() > 0) {
                selection = (selection - 1 + chambre.GetMeubleCount()) % chambre.GetMeubleCount();
                if (selection < 0) selection = 0;
                std::printf("[VR-09] meuble %d selectionne\n", selection);
            }
            gpNextSelWasDown = gpNextSel;
            gpPrevSelWasDown = gpPrevSel;

            // Annulation de la selection (Backspace).
            if (input.keyboard.IsKeyPressed(NkKey::NK_BACK) && selection >= 0) {
                std::printf("[VR-09] selection annulee (meuble %d)\n", selection);
                selection = -1;
            }
        }

        // Deplacement d'un meuble selectionne (non tenu) avec I/J/K/L.
        if (selection >= 0 && objetTenu < 0) {
            float mx = 0.f, mz = 0.f;
            if (input.keyboard.IsKeyPressed(NkKey::NK_I)) mz -= 1.f;
            if (input.keyboard.IsKeyPressed(NkKey::NK_K)) mz += 1.f;
            if (input.keyboard.IsKeyPressed(NkKey::NK_J)) mx -= 1.f;
            if (input.keyboard.IsKeyPressed(NkKey::NK_L)) mx += 1.f;
            if (mx != 0.f || mz != 0.f) {
                const float len = std::sqrt(mx * mx + mz * mz);
                mx /= len; mz /= len;
                const float step = 1.5f * dt;
                NkVec3f cur = chambre.GetMeublePosition(selection);
                NkVec3f np = {cur.x + mx * step, cur.y, cur.z + mz * step};
                np = chambre.ClampMeubleToRoom(selection, np);
                if (chambre.IsMeublePositionValid(selection, np)) {
                    chambre.SetMeublePosition(selection, np);
                }
            }
            // Rotation du meuble selectionne sur l'axe Z.
            float rz = 0.f;
            if (input.keyboard.IsKeyPressed(NkKey::NK_Z)) rz += 1.f;
            if (input.keyboard.IsKeyPressed(NkKey::NK_X)) rz -= 1.f;
            if (rz != 0.f) {
                float cur = chambre.GetMeubleRotationZ(selection);
                chambre.SetMeubleRotationZ(selection, cur + rz * 90.f * dt);
            }
        }

        // Saisie / pose d'un meuble vise (touche G / manette A).
        {
            bool gNow = input.keyboard.IsKeyPressed(NkKey::NK_G) || gpGrab;
            if (gNow && !gWasDown) {
                if (objetTenu < 0) {
                    int idx = viserObjet(camera);
                    if (idx >= 0) {
                        objetTenu = idx;
                        selection = idx;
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

            // Annulation de la prise (touche R / manette B) : on remet le meuble a sa place.
            if (objetTenu >= 0 && (input.keyboard.IsKeyPressed(NkKey::NK_R) || (gpCancel && !gpCancelWasDown))) {
                chambre.SetMeublePosition(objetTenu, positionAvantPrise);
                std::printf("[VR-09] prise annulee, meuble %d replace\n", objetTenu);
                objetTenu = -1;
            }

            // Porte (touche O / manette X). La touche O est detectee par
            // polling (front montant) pour etre fiable sur toutes les plateformes.
            if (gpDoor && !gpDoorWasDown) {
                chambre.ToggleDoor();
                using namespace nkentseu::audio;
                AudioSample craquement = AudioGenerator::GenerateTone(
                    120.f, 0.15f, WaveformType::SAWTOOTH, AUDIO_DEFAULT_SAMPLE_RATE, 0.3f);
                AudioHandle h = AudioEngine::Instance().Play(craquement);
                AudioEngine::Instance().SetSourcePosition(h, 2.0f, 1.0f, 2.0f);
                AudioEngine::Instance().SetSourcePositional(h, true);
                AudioEngine::Instance().SetSourceMinDistance(h, 1.0f);
                AudioEngine::Instance().SetSourceMaxDistance(h, 12.0f);
            }
            bool oNow = input.keyboard.IsKeyPressed(NkKey::NK_O);
            if (oNow && !oWasDown) {
                int art = viserArticule(camera);
                if (art >= 0) {
                    int D = chambre.GetDrawerCount();
                    if (art < D) {
                        chambre.ToggleDrawer(art);
                        std::printf("[VR-09] tiroir %d bascule\n", art);
                    } else {
                        chambre.ToggleCabinetDoor(art - D);
                        std::printf("[VR-09] porte d'armoire %d basculee\n", art - D);
                    }
                } else {
                    chambre.ToggleDoor();
                    std::printf("[VR-09] porte basculee (touche O)\n");
                    // Son de la porte (grincement bref), place a la porte.
                    {
                        using namespace nkentseu::audio;
                        AudioSample craquement = AudioGenerator::GenerateTone(
                            120.f, 0.15f, WaveformType::SAWTOOTH, AUDIO_DEFAULT_SAMPLE_RATE, 0.3f);
                        AudioHandle h = AudioEngine::Instance().Play(craquement);
                        AudioEngine::Instance().SetSourcePosition(h, 2.0f, 1.0f, 2.0f);
                        AudioEngine::Instance().SetSourcePositional(h, true);
                        AudioEngine::Instance().SetSourceMinDistance(h, 1.0f);
                        AudioEngine::Instance().SetSourceMaxDistance(h, 12.0f);
                    }
                }
            }
            oWasDown = oNow;

            // Tiroir coulissant (touche T).
            bool tNow = input.keyboard.IsKeyPressed(NkKey::NK_T);
            if (tNow && !tWasDown) {
                chambre.ToggleDrawer();
                std::printf("[VR-09] tiroir bascule\n");
            }
            tWasDown = tNow;

            // Fenetre coulissante (touches F ou U).
            bool fNow = input.keyboard.IsKeyPressed(NkKey::NK_F);
            bool uNow = input.keyboard.IsKeyPressed(NkKey::NK_U);
            if ((fNow && !fWasDown) || (uNow && !uWasDown)) {
                chambre.ToggleSlidingWindow();
                std::printf("[VR-09] fenetre coulissante basculee\n");
            }
            fWasDown = fNow;
            uWasDown = uNow;

            // Prediction de pose (touche P) : active/inactive pour comparaison
            // de cadence.
            bool pNow = input.keyboard.IsKeyPressed(NkKey::NK_P);
            if (pNow && !pWasDown) {
                bool nouvel = !camera.IsPosePredictionEnabled();
                camera.SetPosePredictionEnabled(nouvel);
                std::printf("[VR-09] prediction de pose : %s\n", nouvel ? "ACTIVE" : "INACTIVE");
            }
            pWasDown = pNow;

            // Surface libre (touche C / manette Y).
            if (gpSurface && !gpSurfaceWasDown) {
                float used = 0.f;
                for (int i = 0; i < chambre.GetMeubleCount(); ++i) {
                    nkentseu::renderer::NkAABB a = chambre.GetMeubleWorldAABB(i);
                    used += (a.max.x - a.min.x) * (a.max.z - a.min.z);
                }
                std::printf("[VR-09] surface libre actuelle = %.2f m2\n",
                            PIECE_LONGUEUR * PIECE_LARGEUR - used);
            }

            gpCancelWasDown = gpCancel;
            gpDoorWasDown = gpDoor;
            gpSurfaceWasDown = gpSurface;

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
        chambre.UpdateDrawers(dt);
        chambre.UpdateSlidingWindows(dt);
        chambre.UpdateCabinetDoors(dt);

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
                r3d->SetIBLStrength(0.75f);

                NkLightDesc soleil;
                soleil.type = NkLightType::NK_DIRECTIONAL;
                soleil.direction = { -0.4f, -0.8f, -0.3f };
                soleil.color = { 1.f, 0.97f, 0.90f };
                soleil.intensity = 3.0f;
                soleil.castShadow = true;
                sctx.lights.PushBack(soleil);

                // Lumiere de la fenetre (est) pour un eclairage plus naturel.
                NkLightDesc fenetre;
                fenetre.type = NkLightType::NK_DIRECTIONAL;
                fenetre.direction = { -1.f, -0.4f, 0.f };
                fenetre.color = { 0.85f, 0.92f, 1.f };
                fenetre.intensity = 2.0f;
                fenetre.castShadow = false;
                sctx.lights.PushBack(fenetre);

                // Lampe de bureau : lumiere ponctuelle chaude.
                {
                    NkLightDesc lampe;
                    lampe.type = NkLightType::NK_POINT;
                    lampe.position = {0.f, 0.95f, 0.f};
                    lampe.color = {1.f, 0.9f, 0.7f};
                    lampe.intensity = 5.f;
                    lampe.range = 5.f;
                    lampe.castShadow = false;
                    sctx.lights.PushBack(lampe);
                }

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
                    txt.aabb = {{-1.1f, 1.25f, -1.92f}, {-0.1f, 1.85f, -1.86f}};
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

    sauverPositions();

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
