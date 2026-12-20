// test_panneau.cpp - verifie la lisibilite et ecrit panneau.ppm (la texture rendue).
// Compilation : g++ -std=c++17 test_panneau.cpp -o test_panneau && ./test_panneau
#include <cstdio>
#include "panneau.h"
using namespace rihen;

static int echecs = 0;
#define VERIF(cond, msg) do { if (!(cond)) { std::printf("ECHEC : %s\n", msg); ++echecs; } \
                              else std::printf("ok    : %s\n", msg); } while (0)

int main() {
    // 1,5 degre a 2 m -> environ 5,2 cm
    float h = hauteur_caractere(2.0f, 1.5f);
    VERIF(std::fabs(h - 0.0524f) < 0.001f, "caractere de 1,5 deg a 2 m = 5,2 cm");
    VERIF(std::fabs(angle_caractere_deg(h, 2.0f) - 1.5f) < 0.01f, "angle retrouve a partir de la hauteur");

    StylePanneau st;
    VERIF(contraste(st.texte, st.fond) >= 7.0f, "contraste texte/fond >= 7 (tres lisible)");

    InfosChambre c; c.ms_image = 11.1f;  // exemple d'affichage, PAS une mesure
    auto lignes = lignes_chambre(c);
    VERIF(lignes.size() == 5, "5 lignes : pas plus de 6 pour rester lisible");

    Texture tex = rendre_panneau(lignes, st);
    VERIF(tex.largeur > 0 && tex.hauteur > 0 &&
          tex.rgba.size() == size_t(tex.largeur) * tex.hauteur * 4, "texture RGBA coherente");
    int clairs = 0;
    for (size_t i = 0; i < tex.rgba.size(); i += 4) clairs += tex.rgba[i] > 128;
    VERIF(clairs > 500, "du texte clair est bien dessine sur le fond");

    PoseTete t;
    PosePanneau p = poser_panneau(t, tex, st.pixelsParPoint, 1.8f, 1.5f);
    VERIF(std::fabs(dot(p.normale, t.avant) + 1.0f) < 1e-4f, "le panneau fait face a la tete");
    VERIF(p.largeur_m > 0.3f && p.largeur_m < 1.5f, "largeur physique raisonnable (0,3 a 1,5 m)");
    float hCar = hauteur_caractere(1.8f, 1.5f);
    float metreParPoint = p.hauteur_m / (tex.hauteur / float(st.pixelsParPoint));
    VERIF(std::fabs(angle_caractere_deg(7 * metreParPoint, 1.8f) - 1.5f) < 0.05f,
          "caractere vu sous 1,5 deg a 1,8 m");
    (void)hCar;

    FILE* f = std::fopen("panneau.ppm", "wb");
    if (f) {
        std::fprintf(f, "P6\n%d %d\n255\n", tex.largeur, tex.hauteur);
        for (size_t i = 0; i < tex.rgba.size(); i += 4) std::fwrite(&tex.rgba[i], 1, 3, f);
        std::fclose(f);
        std::printf("texture ecrite : panneau.ppm (%d x %d)\n", tex.largeur, tex.hauteur);
    }
    std::printf(echecs ? "\n%d echec(s)\n" : "\nTOUS LES TESTS PASSENT\n", echecs);
    return echecs ? 1 : 0;
}
