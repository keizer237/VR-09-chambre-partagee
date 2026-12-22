// bench_panneau.cpp - optimisation mesuree AVANT / APRES : le panneau du jalon 3.
//   AVANT : la texture du panneau est re-rendue a chaque image (936 x 528 pixels, ~2 Mo).
//   APRES : on ne la re-rend que lorsque le texte change (une fois par seconde environ).
// Les deux versions fournissent une texture valide A CHAQUE image : seul le travail inutile change.
// Les dossiers jalon3/ et jalon4/ sont cote a cote a la racine du depot.
//
// g++ -std=c++17 -O2 bench_panneau.cpp -o bench_panneau && ./bench_panneau
// (compilez en -O2 : le mode Debug n'a aucun sens pour une mesure de performance)
#include <cstdio>
#include "../../jalon3/panneau/panneau.h"
#include "bench.h"
using namespace rihen;

static volatile unsigned sink = 0;  // empeche le compilateur de supprimer le travail

static InfosChambre infos_a_l_image(int image) {
    InfosChambre c;
    c.ms_image = 11.0f + float(image / 90) * 0.1f;  // le texte change une fois par seconde a 90 Hz
    return c;
}

int main() {
    ConfigMesure cfg;  // 120 images d'echauffement, 600 mesurees
    StylePanneau style;

    // ---- AVANT ----
    int image = 0;
    auto avant = mesurer_images([&] {
        Texture t = rendre_panneau(lignes_chambre(infos_a_l_image(image++)), style);
        sink = sink + t.rgba[t.rgba.size() / 2];
    }, cfg);

    // ---- APRES ----
    image = 0;
    std::vector<std::string> dernieres;
    Texture cache;
    int rendus = 0;
    auto apres = mesurer_images([&] {
        auto lignes = lignes_chambre(infos_a_l_image(image++));
        if (lignes != dernieres) {  // le seul test ajoute
            cache = rendre_panneau(lignes, style);
            dernieres = lignes;
            ++rendus;
        }
        sink = sink + cache.rgba[cache.rgba.size() / 2];
    }, cfg);

    Stats sa = calculer_stats(avant), sp = calculer_stats(apres);
    Comparaison c = comparer(sa, sp);
    std::printf("%s\n%s\n", formater("AVANT", sa).c_str(), formater("APRES", sp).c_str());
    std::printf("rendus de texture APRES : %d sur %d images\n", rendus, cfg.echauffement + cfg.images);
    std::printf("gain mediane : %.4f ms (%.1f %%)  seuil de bruit %.4f ms  -> %s\n",
                c.gain_ms, c.gain_pct, c.seuil_bruit_ms,
                c.significatif ? "SIGNIFICATIF" : "non significatif");
    std::printf("part du budget a 90 Hz (%.2f ms) liberee : %.1f %%\n", budget_pour(90.0),
                100.0 * c.gain_ms / budget_pour(90.0));
    ecrire_csv("mesures_panneau.csv", "avant", avant, false);
    ecrire_csv("mesures_panneau.csv", "apres", apres, true);
    std::printf("mesures brutes : mesures_panneau.csv\n");
    return 0;
}
