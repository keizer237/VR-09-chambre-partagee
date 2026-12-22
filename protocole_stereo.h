// protocole_stereo.h - mesure automatique du cout de la stereo DANS le simulateur.
// Enchaine : mono, stereo, mono, stereo (ABAB : l'echauffement thermique du GPU ou du
// processeur ne favorise alors aucun des deux modes), puis calcule le cout.
//
// Usage dans la boucle de rendu :
//   ProtocoleStereo proto(90.0);                 // frequence visee : 90 Hz
//   while (...) {
//       proto.Debut();
//       if (proto.Mode() == ModeRendu::MONO_GAUCHE) rendre_oeil(gauche);
//       else { rendre_oeil(gauche); rendre_oeil(droit); }
//       presenter();                              // DANS la mesure, sinon on ne mesure pas le GPU
//       proto.Fin();
//       if (proto.Termine()) { proto.Rapport("mesures/stereo.csv"); break; }
//   }
#pragma once
#include <string>
#include <vector>

#include "bench.h"

namespace rihen {

enum class ModeRendu { MONO_GAUCHE, STEREO };

class ProtocoleStereo {
public:
    explicit ProtocoleStereo(double hz = 90.0, ConfigMesure cfg = ConfigMesure{})
        : mCfg(cfg), mBudget(budget_pour(hz)) {
        mPhases = {ModeRendu::MONO_GAUCHE, ModeRendu::STEREO, ModeRendu::MONO_GAUCHE, ModeRendu::STEREO};
    }

    ModeRendu Mode() const { return mPhases[mPhase < mPhases.size() ? mPhase : mPhases.size() - 1]; }
    bool Termine() const { return mPhase >= mPhases.size(); }

    void Debut() { mT0 = std::chrono::steady_clock::now(); }
    void Fin() {
        double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - mT0).count();
        Enregistrer(ms);
    }

    // Injecte une duree deja mesuree (utilise par les tests).
    void Enregistrer(double ms) {
        if (Termine()) return;
        if (mIndex >= mCfg.echauffement)
            (Mode() == ModeRendu::MONO_GAUCHE ? mMono : mStereo).push_back(ms);
        if (++mIndex >= mCfg.echauffement + mCfg.images) { ++mPhase; mIndex = 0; }
    }

    const std::vector<double>& Mono() const { return mMono; }
    const std::vector<double>& Stereo() const { return mStereo; }
    CoutStereo Resultat() const {
        return cout_stereo(calculer_stats(mMono), calculer_stats(mStereo), mBudget);
    }

    // Affiche le resultat et ecrit les mesures brutes en CSV.
    void Rapport(const char* csv = nullptr) const {
        Stats m = calculer_stats(mMono), s = calculer_stats(mStereo);
        CoutStereo c = cout_stereo(m, s, mBudget);
        std::printf("%s\n%s\n", formater("MONO (1 oeil)", m).c_str(), formater("STEREO", s).c_str());
        std::printf("surcout stereo : %.3f ms  facteur x%.2f  budget %.2f ms  marge (p95) %.2f ms  -> %s\n",
                    c.surcout_ms, c.facteur, c.budget_ms, c.marge_ms,
                    c.dans_budget ? "DANS LE BUDGET" : "BUDGET DEPASSE");
        if (csv) {
            ecrire_csv(csv, "mono", mMono);
            ecrire_csv(csv, "stereo", mStereo);
        }
    }

private:
    ConfigMesure mCfg;
    double mBudget;
    std::vector<ModeRendu> mPhases;
    size_t mPhase = 0;
    int mIndex = 0;
    std::chrono::steady_clock::time_point mT0;
    std::vector<double> mMono, mStereo;
};

}  // namespace rihen
