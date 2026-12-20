// son_math.h - mathematique du son place, SANS dependance au moteur.
// Sert de reference (ce que NKAudio doit reproduire) et de base aux tests.
// Repere : main droite, y vers le haut, l'avant de la tete est -z (convention NKAudio).
#pragma once
#include <algorithm>
#include <cmath>

namespace rihen {

struct V3 { float x, y, z; };
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float norme(V3 a) { return std::sqrt(dot(a, a)); }
inline V3 normaliser(V3 a) {
    float n = norme(a);
    return n > 1e-8f ? a * (1.0f / n) : V3{0, 0, -1};
}

// Pose de la tete dans le monde (position des deux oreilles = milieu des deux yeux).
struct PoseTete {
    V3 pos{0, 1.6f, 0};
    V3 avant{0, 0, -1};
    V3 haut{0, 1, 0};
    V3 droite() const { return normaliser(cross(avant, haut)); }
};

struct GainsStereo {
    float gauche, droite;  // gains finaux (attenuation comprise)
    float distance;        // en metres
    float lateral;         // -1 = plein gauche, +1 = plein droite
};

// Attenuation "loi inverse" avec distance minimale et silence a distMax,
// comme AttenuationModel::INVERSE de NKAudio (minDistance / maxDistance).
inline float attenuation_inverse(float dist, float distMin, float distMax) {
    if (dist >= distMax) return 0.0f;
    return std::min(1.0f, distMin / std::max(dist, 1e-3f));
}

// Panoramique a puissance constante : gauche^2 + droite^2 = attenuation^2.
inline GainsStereo gains_stereo(const PoseTete& t, V3 source,
                                float distMin = 1.0f, float distMax = 12.0f) {
    V3 d = source - t.pos;
    float dist = std::max(norme(d), 1e-3f);
    float lat = std::max(-1.0f, std::min(1.0f, dot(d, t.droite()) / dist));
    float att = attenuation_inverse(dist, distMin, distMax);
    float ang = (lat + 1.0f) * 0.5f * 1.57079633f;
    return {att * std::cos(ang), att * std::sin(ang), dist, lat};
}

}  // namespace rihen
