// bench.h - mesure du temps d'image : statistiques, cout de la stereo, comparaison avant/apres.
// Sans dependance (C++17 standard). Toutes les durees sont en millisecondes.
#pragma once
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace rihen {

// ---- Statistiques ------------------------------------------------------------
struct Stats {
    size_t n = 0;
    double moyenne = 0, mediane = 0, p95 = 0, p99 = 0, min = 0, max = 0;
    double mad = 0;  // ecart absolu median : mesure de bruit robuste aux pics
};

// Percentile par interpolation lineaire sur un tableau TRIE (p dans [0,1]).
inline double percentile(const std::vector<double>& tri, double p) {
    if (tri.empty()) return 0.0;
    double rang = p * double(tri.size() - 1);
    size_t i = size_t(rang);
    if (i + 1 >= tri.size()) return tri.back();
    return tri[i] + (rang - double(i)) * (tri[i + 1] - tri[i]);
}

inline Stats calculer_stats(std::vector<double> ms) {
    Stats s;
    if (ms.empty()) return s;
    std::sort(ms.begin(), ms.end());
    s.n = ms.size();
    double somme = 0;
    for (double v : ms) somme += v;
    s.moyenne = somme / double(s.n);
    s.mediane = percentile(ms, 0.5);
    s.p95 = percentile(ms, 0.95);
    s.p99 = percentile(ms, 0.99);
    s.min = ms.front();
    s.max = ms.back();
    std::vector<double> dev;
    for (double v : ms) dev.push_back(std::fabs(v - s.mediane));
    std::sort(dev.begin(), dev.end());
    s.mad = percentile(dev, 0.5);
    return s;
}

inline std::string formater(const char* titre, const Stats& s) {
    char b[256];
    std::snprintf(b, sizeof b,
                  "%-14s n=%zu  mediane %.3f ms  moyenne %.3f  p95 %.3f  p99 %.3f  min %.3f  max %.3f",
                  titre, s.n, s.mediane, s.moyenne, s.p95, s.p99, s.min, s.max);
    return b;
}

// ---- Cout de la stereo -----------------------------------------------------------
struct CoutStereo {
    double mono_ms = 0, stereo_ms = 0;  // medianes
    double surcout_ms = 0;              // stereo - mono
    double facteur = 0;                 // stereo / mono (2,0 = le cout double)
    double budget_ms = 0;               // 1000 / frequence d'affichage
    double marge_ms = 0;                // budget - p95 stereo (negatif = depassement)
    bool dans_budget = false;           // p95 stereo <= budget
};

inline double budget_pour(double hz) { return 1000.0 / hz; }  // 90 Hz -> 11,11 ms

inline CoutStereo cout_stereo(const Stats& mono, const Stats& stereo, double budget_ms) {
    CoutStereo c;
    c.mono_ms = mono.mediane;
    c.stereo_ms = stereo.mediane;
    c.surcout_ms = stereo.mediane - mono.mediane;
    c.facteur = mono.mediane > 0 ? stereo.mediane / mono.mediane : 0;
    c.budget_ms = budget_ms;
    c.marge_ms = budget_ms - stereo.p95;
    c.dans_budget = stereo.p95 <= budget_ms;
    return c;
}

// ---- Comparaison avant / apres -------------------------------------------------------
struct Comparaison {
    double avant_ms = 0, apres_ms = 0;  // medianes
    double gain_ms = 0;                 // avant - apres (positif = plus rapide)
    double gain_pct = 0;
    double seuil_bruit_ms = 0;          // en dessous, la difference peut etre du bruit
    bool significatif = false;
};

// Erreur-type robuste de la mediane : 1,4826 * MAD * 1,2533 / sqrt(n).
inline double erreur_mediane(const Stats& s) {
    return s.n ? 1.4826 * s.mad * 1.2533 / std::sqrt(double(s.n)) : 0.0;
}

inline Comparaison comparer(const Stats& avant, const Stats& apres) {
    Comparaison c;
    c.avant_ms = avant.mediane;
    c.apres_ms = apres.mediane;
    c.gain_ms = avant.mediane - apres.mediane;
    c.gain_pct = avant.mediane > 0 ? 100.0 * c.gain_ms / avant.mediane : 0;
    double ea = erreur_mediane(avant), eb = erreur_mediane(apres);
    c.seuil_bruit_ms = 3.0 * std::sqrt(ea * ea + eb * eb);  // 3 erreurs-types
    c.significatif = std::fabs(c.gain_ms) > c.seuil_bruit_ms;
    return c;
}

// ---- Prise de mesures ---------------------------------------------------------------------
struct ConfigMesure {
    int echauffement = 120;  // images ignorees (caches, pilote, horloges du GPU)
    int images = 600;        // images mesurees (>= 600 recommande a 90 Hz : ~7 s)
};

// Mesure une fonction 'image' (une image complete) : echauffement, puis N mesures.
inline std::vector<double> mesurer_images(const std::function<void()>& image,
                                          const ConfigMesure& cfg = ConfigMesure{}) {
    using horloge = std::chrono::steady_clock;
    for (int i = 0; i < cfg.echauffement; ++i) image();
    std::vector<double> ms;
    ms.reserve(size_t(cfg.images));
    for (int i = 0; i < cfg.images; ++i) {
        auto t0 = horloge::now();
        image();
        auto t1 = horloge::now();
        ms.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
    }
    return ms;
}

// Ecrit des mesures en CSV (etiquette,index,ms) : a joindre au rapport.
inline bool ecrire_csv(const char* chemin, const std::string& etiquette,
                       const std::vector<double>& ms, bool ajouter = true) {
    FILE* f = std::fopen(chemin, ajouter ? "ab" : "wb");
    if (!f) return false;
    if (!ajouter || std::ftell(f) == 0) std::fprintf(f, "etiquette,index,ms\n");
    for (size_t i = 0; i < ms.size(); ++i)
        std::fprintf(f, "%s,%zu,%.4f\n", etiquette.c_str(), i, ms[i]);
    std::fclose(f);
    return true;
}

}  // namespace rihen
