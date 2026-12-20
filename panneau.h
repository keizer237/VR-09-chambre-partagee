// panneau.h - panneau d'information lisible en VR (VR-09).
// 1) taille de caractere en angle (lisibilite), 2) texture RGBA rendue sans dependance,
// 3) pose du panneau dans la chambre (quad face a la tete au demarrage, puis fixe).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "../son/son_math.h"
#include "police5x7.h"

namespace rihen {

// ---- 1. Lisibilite -------------------------------------------------------
// Hauteur physique (m) d'un caractere pour qu'il soit vu sous 'angle_deg' a 'distance_m'.
inline float hauteur_caractere(float distance_m, float angle_deg) {
    return 2.0f * distance_m * std::tan(angle_deg * 0.5f * 3.14159265f / 180.0f);
}
// Angle (degres) sous lequel on voit un caractere de 'hauteur_m' a 'distance_m'.
inline float angle_caractere_deg(float hauteur_m, float distance_m) {
    return 2.0f * std::atan(hauteur_m / (2.0f * distance_m)) * 180.0f / 3.14159265f;
}

// Contraste WCAG entre deux couleurs sRGB (1 a 21). >= 7 : tres lisible.
inline float luminance(uint8_t r, uint8_t g, uint8_t b) {
    auto lin = [](uint8_t v) {
        float c = v / 255.0f;
        return c <= 0.03928f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
    };
    return 0.2126f * lin(r) + 0.7152f * lin(g) + 0.0722f * lin(b);
}
inline float contraste(const uint8_t a[3], const uint8_t b[3]) {
    float la = luminance(a[0], a[1], a[2]), lb = luminance(b[0], b[1], b[2]);
    if (la < lb) std::swap(la, lb);
    return (la + 0.05f) / (lb + 0.05f);
}

// ---- 2. Texture ------------------------------------------------------------
struct Texture {
    int largeur = 0, hauteur = 0;
    std::vector<uint8_t> rgba;  // largeur * hauteur * 4, ligne 0 = haut
};

struct StylePanneau {
    uint8_t fond[3] = {16, 20, 28};
    uint8_t texte[3] = {245, 245, 245};
    int pixelsParPoint = 6;  // un point de la police 5x7 = 6 x 6 pixels
    int marge = 3;           // en cases de caractere
};

inline char vers_majuscule_ascii(unsigned char c) {
    if (c >= 'a' && c <= 'z') return char(c - 32);
    return char(c);
}

// Retire les accents UTF-8 usuels du francais (e, a, u, c, i, o...) pour la police 5x7.
inline std::string simplifier(const std::string& s) {
    static const struct { const char* utf8; char c; } t[] = {
        {"\xC3\xA9", 'E'}, {"\xC3\xA8", 'E'}, {"\xC3\xAA", 'E'}, {"\xC3\xAB", 'E'},
        {"\xC3\x89", 'E'}, {"\xC3\x88", 'E'}, {"\xC3\xA0", 'A'}, {"\xC3\xA2", 'A'},
        {"\xC3\x80", 'A'}, {"\xC3\xB9", 'U'}, {"\xC3\xBB", 'U'}, {"\xC3\xA7", 'C'},
        {"\xC3\xAE", 'I'}, {"\xC3\xAF", 'I'}, {"\xC3\xB4", 'O'}, {"\xC3\xB6", 'O'},
        {"\xC2\xB2", '2'},
    };
    std::string out;
    for (size_t i = 0; i < s.size();) {
        bool trouve = false;
        for (const auto& e : t) {
            size_t n = std::char_traits<char>::length(e.utf8);
            if (s.compare(i, n, e.utf8) == 0) { out += e.c; i += n; trouve = true; break; }
        }
        if (!trouve) { out += s[i]; ++i; }
    }
    return out;
}

// Rend les lignes de texte dans une texture RGBA. Une case de caractere = 6 x 8 points.
inline Texture rendre_panneau(const std::vector<std::string>& lignes,
                              const StylePanneau& st = StylePanneau{}) {
    std::vector<std::string> L;
    size_t maxCar = 1;
    for (const auto& l : lignes) {
        L.push_back(simplifier(l));
        maxCar = std::max(maxCar, L.back().size());
    }
    const int S = st.pixelsParPoint, M = st.marge;
    Texture tex;
    tex.largeur = int(maxCar + 2 * M) * 6 * S;
    tex.hauteur = int(L.size() + 2 * M) * 8 * S;
    tex.rgba.assign(size_t(tex.largeur) * tex.hauteur * 4, 0);
    auto poser = [&](int x, int y, const uint8_t c[3]) {
        size_t i = (size_t(y) * tex.largeur + x) * 4;
        tex.rgba[i] = c[0]; tex.rgba[i + 1] = c[1]; tex.rgba[i + 2] = c[2]; tex.rgba[i + 3] = 255;
    };
    for (int y = 0; y < tex.hauteur; ++y)
        for (int x = 0; x < tex.largeur; ++x) poser(x, y, st.fond);
    for (size_t li = 0; li < L.size(); ++li)
        for (size_t ci = 0; ci < L[li].size(); ++ci) {
            const Glyphe5x7* g = chercher_glyphe(vers_majuscule_ascii((unsigned char)L[li][ci]));
            if (!g) g = chercher_glyphe('?');
            int ox = int(ci + M) * 6 * S, oy = int(li + M) * 8 * S;
            for (int r = 0; r < 7; ++r)
                for (int b = 0; b < 5; ++b)
                    if (g->lignes[r] & (1 << (4 - b)))
                        for (int dy = 0; dy < S; ++dy)
                            for (int dx = 0; dx < S; ++dx)
                                poser(ox + b * S + dx, oy + r * S + dy, st.texte);
        }
    return tex;
}

// ---- 3. Pose dans la chambre -------------------------------------------------
struct PosePanneau {
    V3 centre, droite, haut, normale;  // normale : vers la tete
    float largeur_m = 0, hauteur_m = 0;
    V3 coin(int i) const {  // 0 = haut-gauche, 1 = haut-droit, 2 = bas-droit, 3 = bas-gauche
        float sx = (i == 1 || i == 2) ? 0.5f : -0.5f, sy = (i < 2) ? 0.5f : -0.5f;
        return centre + droite * (sx * largeur_m) + haut * (sy * hauteur_m);
    }
};

// Place le panneau devant la tete a 'distance_m', a hauteur des yeux - 0.1 m, face a elle.
// Taille physique deduite de la lisibilite : une case de texte 6x8 points mesure
// (8/7) x hauteur_caractere en hauteur. A appeler UNE fois, puis le panneau reste fixe.
inline PosePanneau poser_panneau(const PoseTete& t, const Texture& tex, int pixelsParPoint,
                                 float distance_m = 1.8f, float angle_car_deg = 1.5f) {
    float hc = hauteur_caractere(distance_m, angle_car_deg);  // 7 points
    float metreParPixel = (hc / 7.0f) / float(pixelsParPoint);
    V3 avantPlat = normaliser({t.avant.x, 0.0f, t.avant.z});
    PosePanneau p;
    p.centre = t.pos + avantPlat * distance_m + V3{0, -0.1f, 0};
    p.normale = avantPlat * -1.0f;
    p.droite = normaliser(cross({0, 1, 0}, p.normale));
    p.haut = {0, 1, 0};
    p.largeur_m = tex.largeur * metreParPixel;
    p.hauteur_m = tex.hauteur * metreParPixel;
    return p;
}

// ---- Contenu VR-09 --------------------------------------------------------------
struct InfosChambre {
    float longueur_m = 7.0f, largeur_m = 4.0f, hauteur_m = 2.90f;
    int collisions = 0;
    float ms_image = 0.0f;
};

inline std::string un_decimal(float v, int dec) {
    char buf[32];
    std::snprintf(buf, sizeof buf, dec == 2 ? "%.2f" : dec == 1 ? "%.1f" : "%.0f", v);
    std::string s = buf;
    for (auto& c : s) if (c == '.') c = ',';
    return s;
}

inline std::vector<std::string> lignes_chambre(const InfosChambre& c) {
    return {
        "CHAMBRE PARTAGEE",
        std::string("PIECE ") + un_decimal(c.longueur_m, 0) + " X " + un_decimal(c.largeur_m, 0) +
            " X " + un_decimal(c.hauteur_m, 2) + " M",
        std::string("SOL ") + un_decimal(c.longueur_m * c.largeur_m, 0) + " M2",
        std::string("COLLISIONS ") + std::to_string(c.collisions),
        std::string("IMAGE ") + un_decimal(c.ms_image, 1) + " MS",
    };
}

}  // namespace rihen
