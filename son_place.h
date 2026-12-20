// son_place.h - sons places dans la chambre VR-09, branches sur NKAudio 1.0.0
// (kit du 2026-11-07). API utilisee, verifiee dans NkAudio.h :
//   AudioEngine::Instance().Initialize(AudioEngineConfig)   (enableHrtf = true)
//   AudioEngine::GenerateSyntheticHrtf()                    (HRTF sans fichier)
//   AudioEngine::SetListenerPosition / SetListenerOrientation
//   AudioEngine::Play(sample, VoiceParams) + VoiceParams::source3d (AudioSource3D)
//   AudioEngine::SetSourcePosition / Stop / Shutdown, AudioLoader::Free
#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "NKAudio/NkAudio.h"
#include "son_math.h"

namespace rihen {

namespace na = nkentseu::audio;

class SonPlace {
public:
    struct Emetteur {
        std::string nom;      // ex. "porte_armoire", "tiroir_bureau"
        V3 pos;               // position monde, en metres
        na::AudioSample son;  // son synthetique de l'objet
        na::AudioHandle voix; // voix en cours (invalide si au repos)
    };

    // A appeler une fois, avant la boucle VR.
    bool Init() {
        na::AudioEngineConfig cfg;
        cfg.enableHrtf = true;      // rendu binaural
        cfg.enableDoppler = false;  // pieces statiques : pas de Doppler parasite
        if (!na::AudioEngine::Instance().Initialize(cfg)) return false;
        // Modele spherique (ITD/ILD) : aucun fichier .nkhrtf requis.
        mHrtf = na::AudioEngine::Instance().GenerateSyntheticHrtf();
        mPret = true;
        return true;
    }

    // Declare un objet sonore. Les sons sont synthetises : aucun fichier a livrer.
    // Reserve a l'avance : les adresses des emetteurs doivent rester stables.
    void Declarer(const std::string& nom, V3 pos, na::AudioSample son) {
        mEmetteurs.push_back({nom, pos, son, na::AUDIO_HANDLE_INVALID});
    }

    // Sons types pour VR-09.
    static na::AudioSample SonGrincement() {  // porte d'armoire / de chambre
        return na::AudioGenerator::GenerateChirp(180.0f, 520.0f, 0.9f);
    }
    static na::AudioSample SonTiroir() {      // glissement d'un tiroir
        return na::AudioGenerator::GenerateNoise(0.45f, na::WaveformType::NOISE_PINK,
                                                 na::AUDIO_DEFAULT_SAMPLE_RATE, 0.5f);
    }
    static na::AudioSample SonBalise() {      // repere continu pour tester le placement
        return na::AudioGenerator::GenerateTone(440.0f, 1.0f, na::WaveformType::SINE,
                                                na::AUDIO_DEFAULT_SAMPLE_RATE, 0.4f);
    }

    // Joue le son d'un objet a sa position (ex. quand l'enfant ouvre la porte).
    bool Declencher(const std::string& nom, bool boucle = false) {
        Emetteur* e = Trouver(nom);
        if (!mPret || !e) return false;
        na::VoiceParams p;
        p.looping = boucle;
        p.source3d.positional = true;
        p.source3d.useHrtf = mHrtf;
        p.source3d.useDoppler = false;
        p.source3d.attenuationModel = na::AttenuationModel::INVERSE;
        p.source3d.minDistance = 1.0f;
        p.source3d.maxDistance = 12.0f;  // > diagonale de la chambre (7 x 4 m)
        p.source3d.position[0] = e->pos.x;
        p.source3d.position[1] = e->pos.y;
        p.source3d.position[2] = e->pos.z;
        e->voix = na::AudioEngine::Instance().Play(e->son, p);
        return e->voix.IsValid();
    }

    // A appeler CHAQUE IMAGE avec la pose de la tete (milieu des deux yeux).
    // Sans cela, le son reste colle a l'ancienne position de la tete.
    void MettreAJourTete(const PoseTete& t) {
        if (!mPret) return;
        auto& m = na::AudioEngine::Instance();
        m.SetListenerPosition(t.pos.x, t.pos.y, t.pos.z);
        m.SetListenerOrientation(t.avant.x, t.avant.y, t.avant.z, t.haut.x, t.haut.y, t.haut.z);
    }

    // Quand un objet est deplace (S2), le son le suit.
    void DeplacerObjet(const std::string& nom, V3 pos) {
        Emetteur* e = Trouver(nom);
        if (!e) return;
        e->pos = pos;
        if (mPret && e->voix.IsValid())
            na::AudioEngine::Instance().SetSourcePosition(e->voix, pos.x, pos.y, pos.z);
    }

    void Arreter() {
        if (!mPret) return;
        for (auto& e : mEmetteurs) {
            if (e.voix.IsValid()) na::AudioEngine::Instance().Stop(e.voix);
            na::AudioLoader::Free(e.son);
        }
        mEmetteurs.clear();
        na::AudioEngine::Instance().Shutdown();
        mPret = false;
    }

    bool HrtfActif() const { return mHrtf; }

private:
    Emetteur* Trouver(const std::string& nom) {
        for (auto& e : mEmetteurs)
            if (e.nom == nom) return &e;
        return nullptr;
    }
    std::vector<Emetteur> mEmetteurs;
    bool mPret = false;
    bool mHrtf = false;
};

}  // namespace rihen
