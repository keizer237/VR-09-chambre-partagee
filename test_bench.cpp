// test_bench.cpp - verifie les statistiques, le cout de la stereo et la comparaison.
// g++ -std=c++17 -Wall -Wextra test_bench.cpp -o test_bench && ./test_bench
#include <cstdio>
#include <random>
#include "protocole_stereo.h"
using namespace rihen;

static int echecs = 0;
#define VERIF(cond, msg) do { if (!(cond)) { std::printf("ECHEC : %s\n", msg); ++echecs; } \
                              else std::printf("ok    : %s\n", msg); } while (0)

static std::vector<double> bruit(double centre, double sigma, size_t n, unsigned graine) {
    std::mt19937 g(graine);
    std::normal_distribution<double> d(centre, sigma);
    std::vector<double> v;
    for (size_t i = 0; i < n; ++i) v.push_back(d(g));
    return v;
}

int main() {
    // Statistiques sur 1..100
    std::vector<double> c;
    for (int i = 1; i <= 100; ++i) c.push_back(i);
    Stats s = calculer_stats(c);
    VERIF(s.n == 100 && s.min == 1 && s.max == 100, "n, min, max");
    VERIF(std::fabs(s.mediane - 50.5) < 1e-9, "mediane de 1..100 = 50,5");
    VERIF(std::fabs(s.p95 - 95.05) < 1e-9, "p95 de 1..100 = 95,05 (interpolation)");
    VERIF(std::fabs(s.moyenne - 50.5) < 1e-9, "moyenne de 1..100 = 50,5");

    // Budget
    VERIF(std::fabs(budget_pour(90.0) - 11.111) < 0.001, "budget a 90 Hz = 11,11 ms");
    VERIF(std::fabs(budget_pour(72.0) - 13.889) < 0.001, "budget a 72 Hz = 13,89 ms");

    // Cout de la stereo : mono 5 ms, stereo 9,5 ms
    Stats mono = calculer_stats(bruit(5.0, 0.1, 600, 1));
    Stats ster = calculer_stats(bruit(9.5, 0.1, 600, 2));
    CoutStereo cs = cout_stereo(mono, ster, budget_pour(90.0));
    VERIF(std::fabs(cs.surcout_ms - 4.5) < 0.05, "surcout stereo ~ 4,5 ms");
    VERIF(std::fabs(cs.facteur - 1.9) < 0.05, "facteur stereo ~ x1,9");
    VERIF(cs.dans_budget, "9,5 ms tient dans 11,11 ms");
    Stats lourd = calculer_stats(bruit(12.0, 0.1, 600, 3));
    VERIF(!cout_stereo(mono, lourd, budget_pour(90.0)).dans_budget, "12 ms depasse le budget de 90 Hz");

    // Comparaison avant / apres
    Stats avant = calculer_stats(bruit(10.0, 0.4, 600, 4));
    Stats apres = calculer_stats(bruit(8.0, 0.4, 600, 5));
    Comparaison cp = comparer(avant, apres);
    VERIF(cp.significatif && std::fabs(cp.gain_pct - 20.0) < 1.5, "gain de 20 % detecte comme significatif");
    Stats meme = calculer_stats(bruit(10.0, 0.4, 600, 6));
    VERIF(!comparer(avant, meme).significatif, "deux series identiques : pas de gain annonce");
    Stats leger = calculer_stats(bruit(10.02, 0.4, 600, 7));
    VERIF(!comparer(avant, leger).significatif, "0,2 % d'ecart : dans le bruit, non significatif");

    // Mesure reelle d'une fonction qui attend ~2 ms
    ConfigMesure cfg; cfg.echauffement = 5; cfg.images = 30;
    auto ms = mesurer_images([] {
        auto t = std::chrono::steady_clock::now();
        while (std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count() < 2.0) {}
    }, cfg);
    Stats r = calculer_stats(ms);
    VERIF(ms.size() == 30 && r.mediane >= 1.95 && r.mediane < 4.0, "mesurer_images : ~2 ms mesures");

    // Protocole ABAB avec des durees injectees : mono 5 ms, stereo 9 ms
    ConfigMesure pc; pc.echauffement = 3; pc.images = 20;
    ProtocoleStereo p(90.0, pc);
    int phases_vues = 0; ModeRendu dernier = p.Mode();
    while (!p.Termine()) {
        if (p.Mode() != dernier) { ++phases_vues; dernier = p.Mode(); }
        p.Enregistrer(p.Mode() == ModeRendu::MONO_GAUCHE ? 5.0 : 9.0);
    }
    VERIF(phases_vues == 3, "le protocole enchaine mono, stereo, mono, stereo");
    VERIF(p.Mono().size() == 40 && p.Stereo().size() == 40, "40 mesures par mode (2 phases x 20), echauffement exclu");
    VERIF(std::fabs(p.Resultat().surcout_ms - 4.0) < 1e-9, "protocole : surcout = 4 ms");

    std::printf(echecs ? "\n%d echec(s)\n" : "\nTOUS LES TESTS PASSENT\n", echecs);
    return echecs ? 1 : 0;
}
