// test_son.cpp - verifie la reference du son place. Sans NKAudio, sans carte son.
// Compilation : g++ -std=c++17 test_son.cpp -o test_son && ./test_son
#include <cstdio>
#include "son_math.h"
using namespace rihen;

static int echecs = 0;
#define VERIF(cond, msg) do { if (!(cond)) { std::printf("ECHEC : %s\n", msg); ++echecs; } \
                              else std::printf("ok    : %s\n", msg); } while (0)

int main() {
    PoseTete t;  // tete a (0 ; 1,6 ; 0), regarde vers -z
    VERIF(std::fabs(t.droite().x - 1.0f) < 1e-5f, "la droite de la tete est +x quand elle regarde -z");

    auto g = gains_stereo(t, {-2, 1.6f, -1});
    VERIF(g.gauche > g.droite, "source a gauche -> plus fort a gauche");
    auto h = gains_stereo(t, {+2, 1.6f, -1});
    VERIF(h.droite > h.gauche, "source a droite -> plus fort a droite");
    VERIF(std::fabs(g.gauche - h.droite) < 1e-4f, "symetrie gauche/droite");

    auto c = gains_stereo(t, {0, 1.6f, -2});
    VERIF(std::fabs(c.gauche - c.droite) < 1e-4f, "source en face -> gains egaux");

    auto proche = gains_stereo(t, {0, 1.6f, -2});
    auto loin = gains_stereo(t, {0, 1.6f, -6});
    VERIF(loin.gauche < proche.gauche, "source plus loin -> plus faible");
    auto horsPortee = gains_stereo(t, {0, 1.6f, -13});
    VERIF(horsPortee.gauche == 0.0f && horsPortee.droite == 0.0f, "au-dela de 12 m -> silence");

    // La tete tourne de 90 degres a gauche : la source qui etait devant passe a droite.
    PoseTete tg = t;
    tg.avant = {-1, 0, 0};
    auto d = gains_stereo(tg, {0, 1.6f, -2});
    VERIF(d.droite > d.gauche, "tete tournee a gauche -> source de face passe a droite");

    // Puissance constante : g^2 + d^2 = att^2
    auto p = gains_stereo(t, {1, 1.6f, -1}, 1.0f, 12.0f);
    float att = attenuation_inverse(p.distance, 1.0f, 12.0f);
    VERIF(std::fabs(p.gauche * p.gauche + p.droite * p.droite - att * att) < 1e-4f,
          "panoramique a puissance constante");

    std::printf(echecs ? "\n%d echec(s)\n" : "\nTOUS LES TESTS PASSENT\n", echecs);
    return echecs ? 1 : 0;
}
