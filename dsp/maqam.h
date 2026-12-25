/* SPDX-License-Identifier: MPL-2.0
 * SCALE: only tones of an Arabic scale come out of the keyboard. Shared by WUESTENWIND, TRAUERKLOSS and ZUPFKUCHEN.
 * Cents from the tonic, as taught with 24 quarter tones; the augmented second of Hijaz a little narrower, as it is played. */
#pragma once
#include <cmath>
namespace maqam
{
enum { OFF, SNAP, WHITE };   /* off / every key moves to the nearest tone / the white keys are the seven tones, C = tonic */
struct Scale { const char *name; float c[7]; float root; };
static const Scale SCALES[] = {
    {"HIJAZ",    {0, 110, 390, 500, 700, 800, 1000}, 0},
    {"BAYATI",   {0, 150, 300, 500, 700, 800, 1000}, 0},
    {"RAST",     {0, 200, 350, 500, 700, 900, 1050}, 0},
    {"SABA",     {0, 150, 300, 400, 700, 800, 1000}, 0},
    {"NAHAWAND", {0, 200, 300, 500, 700, 800, 1000}, 0},
    {"KURD",     {0, 100, 300, 500, 700, 800, 1000}, 0},
    {"AJAM",     {0, 200, 400, 500, 700, 900, 1100}, 0},
    {"SIKAH",    {0, 150, 350, 550, 700, 850, 1050}, -50},   /* its tonic is itself a quarter tone */
};
constexpr int NSCALES = (int)(sizeof(SCALES) / sizeof(SCALES[0]));
struct Tone { bool on; int key; float cents; int degree; };   /* sounding key + cents next to it */
inline int floorDiv(int a, int b) { return (a >= 0 ? a : a - b + 1) / b; }
/* root: 0..11 (C..B) */
inline Tone map(int key, int mode, int scale, int root) {
    if (mode == OFF) return {true, key, 0, -1};
    const Scale &s = SCALES[scale]; float at; int deg;
    if (mode == WHITE) {
        static const int W[12] = {0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6}; const int oct = floorDiv(key, 12), w = W[key - oct * 12];
        if (w < 0) return {false, key, 0, -1};
        deg = w; at = 1200.f * oct + 100.f * (root > 6 ? root - 12 : root) + s.c[w] + s.root;
    } else {
        const int o = floorDiv(key - root, 12); const float x = 100.f * (key - root - 12 * o); float best = 1e9f; deg = 0; at = 0;
        for (int i = 0; i < 8; ++i) { const float c = i < 7 ? s.c[i] : 1200.f, d = std::fabs(c - x); if (d < best - .01f) { best = d; deg = i % 7; at = c; } }
        at += 1200.f * o + 100.f * root + s.root;
    }
    const int k = (int)std::floor(at / 100 + .5f); return {true, k, at - 100.f * k, deg};
}
}
