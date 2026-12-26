/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WUESTENWIND) */
/* The wind on the panel, live: ropes and grains of sand in flight, over the still picture. Always the same size, whatever the window's,
 * so it costs the same everywhere; nothing of it runs while the air is still. No JUCE here. */
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <vector>
namespace hot {
struct Dice { uint32_t s = 7; float u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) * 5.9604645e-8f; } float b() { return 2 * u() - 1; } };
inline float cl(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float sm(float a, float b, float x) { x = cl((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }
inline float tone(float c) { float z = .80f * std::pow(std::max(0.f, c), 1.16f); z = z * (2.51f * z + .03f) / (z * (2.43f * z + .59f) + .14f); return std::pow(cl(z, 0, 1), .4545f); }
inline uint32_t argb(int a, int r, int g, int b) { return (uint32_t)a << 24 | (uint32_t)r << 16 | (uint32_t)g << 8 | (uint32_t)b; }
/* soft noise that closes at its edges, w x h (powers of two), values about -1..1 as 1/8192 */
struct Noise {
    int lw = 0, lh = 0; std::vector<int16_t> p;
    void make(int lw_, int lh_, int cx0, int cy0, uint32_t seed, int oct)
    {
        lw = lw_; lh = lh_; const int w = 1 << lw, h = 1 << lh; std::vector<float> o((size_t)(w * h)); float amp = 1, sum = 0; Dice q; q.s = seed;
        for (int k = 0; k < oct; ++k) { const int cx = cx0 << k, cy = cy0 << k; std::vector<float> v((size_t)(cx * cy)); for (float &x : v) x = q.b();
            for (int y = 0; y < h; ++y) { const float fy = (float)y * (float)cy / (float)h; const int y0 = (int)fy, y1 = (y0 + 1) % cy; const float uy = sm(0, 1, fy - (float)y0);
                for (int x = 0; x < w; ++x) { const float f = (float)x * (float)cx / (float)w; const int x0 = (int)f, x1 = (x0 + 1) % cx; const float ux = sm(0, 1, f - (float)x0); auto a = [&](int i, int j) { return v[(size_t)(j * cx + i)]; };
                    o[(size_t)(y * w + x)] += amp * ((a(x0, y0) * (1 - ux) + a(x1, y0) * ux) * (1 - uy) + (a(x0, y1) * (1 - ux) + a(x1, y1) * ux) * uy); } }
            sum += amp; amp *= .55f; }
        p.resize(o.size()); for (size_t i = 0; i < o.size(); ++i) p[i] = (int16_t)std::lround(8192 * 1.6f / sum * o[i]);
    }
    /* u, v: the whole range of 32 bits is once round the tile */
    float at(uint32_t u, uint32_t v) const
    {
        const uint32_t mx = (1u << lw) - 1, my = (1u << lh) - 1, x = u >> (32 - lw), y = v >> (32 - lh), x1 = (x + 1) & mx, y1 = (y + 1) & my; const int fx = (int)(u >> (24 - lw)) & 255, fy = (int)(v >> (24 - lh)) & 255;
        const int16_t *a = &p[(size_t)y << lw], *b = &p[(size_t)y1 << lw]; const int t = a[x] * (256 - fx) + a[x1] * fx, q = b[x] * (256 - fx) + b[x1] * fx; return (float)((t >> 8) * (256 - fy) + (q >> 8) * fy) * (1.f / (8192 * 256));
    }
    float at(float u, float v) const { return at(turn(u), turn(v)); }
    static uint32_t turn(double x) { x -= std::floor(x); return (uint32_t)(int64_t)(x * 4294967296.0); }
};
struct Grain { float x, y, vx, vy, life, age, a; };
struct Wind {
    static constexpr int FW = 1500, FH = 960, W = 750, H = 480, Q = 375, BOT = 960;      /* the layer; half and a quarter of it; how far down it blows */
    static constexpr float WX = .955f, WY = -.296f;
    /* from the picture air.png: how freely sand flies there, how bright it is there */
    std::vector<uint8_t> free_, light; Noise n2, vn, fi; std::vector<uint32_t> veil; std::vector<int8_t> gr; std::vector<uint8_t> ve; std::vector<Grain> g; Dice r;
    float gust = 0; double t = 0, v1 = 0, v2 = 0; uint32_t dust[256][32]; bool ready = false;
    static float wx(float fx) { return (fx - 750) * .01f; } static float wy(float fy) { return (480 - fy) * .01027f; }
    void start()
    {
        n2.make(8, 8, 6, 6, 1213, 3); vn.make(9, 10, 4, 22, 977, 5); fi.make(9, 10, 24, 160, 71, 3);
        veil.assign((size_t)(FW * FH), 0); ve.assign((size_t)((Q + 2) * H), 0); gr.resize(65536); for (auto &x : gr) x = (int8_t)std::lround(127 * r.b());
        static const float FL[3] = {1.62f, 1.24f, .98f};      /* pale sand in a low sun: not yellow */
        /* sand in the air over a dark or a bright ground, by how much of it and how much sun: what it adds, and (the red) what it hides */
        for (int i = 0; i < 256; ++i) for (int j = 0; j < 32; ++j) { const float a = .40f * (float)i / 255, li = .16f + .80f * ((float)j + .5f) / 32; int c[3]; for (int k = 0; k < 3; ++k) c[k] = (int)(255 * tone(FL[k] * li * a) * sm(0, .02f, a)); dust[i][j] = argb(c[0], c[0], std::min(c[0], c[1]), std::min(c[0], c[2])); }
        ready = true;
    }
    void step(float dt, float to)
    {
        gust += (to - gust) * (1 - std::exp(-dt / (to > gust ? .22f : .75f))); t += dt; v1 += dt * (1.1f + 6.5f * gust); v2 += dt * (.8f + 5.f * gust);
        const int born = (int)(dt * 8000 * gust * gust + dt * 60 * std::min(1.f, gust * 10) + r.u() * .99f);
        for (int k = 0; k < born && g.size() < 4200; ++k) { Grain q; const bool edge = r.u() < .35f; q.x = edge ? -7.9f : -7.8f + 15.6f * r.u(); q.y = -4.9f + 9.9f * r.u(); if (vn.at((q.x * WX + q.y * WY) * .05f - (float)std::fmod(v1 * .05, 1.0), (-q.x * WY + q.y * WX) * .05f) < .02f + .22f * r.b()) continue;
            const float v = (.7f + 7.f * gust) * (.55f + .7f * r.u()); q.vx = WX * v; q.vy = WY * v + .25f * r.b() * v; q.life = .25f + .8f * r.u(); q.age = 0; q.a = .3f + .7f * r.u() * r.u(); g.push_back(q); }
        for (size_t k = 0; k < g.size();) { Grain &q = g[k]; q.age += dt; if (q.age > q.life || q.x > 8) { q = g.back(); g.pop_back(); continue; } q.vy += dt * 5 * gust * n2.at(q.x * .1f - (float)std::fmod(t * .3, 1.0), q.y * .1f); q.x += q.vx * dt; q.y += q.vy * dt; ++k; }
    }
    /* what flies */
    void makeVeil()
    {
        const int gw = Q + 2; const float amp = .10f * cl(gust * 12, 0, 1) + .72f * gust, lo = .34f - .46f * gust, hi = .86f - .34f * gust; uint8_t rope[1024]; for (int i = 0; i < 1024; ++i) rope[i] = (uint8_t)(255 * cl(sm(lo, hi, (float)(i - 512) / 256) * amp, 0, 1));
        uint8_t shade[256]; for (int i = 0; i < 256; ++i) shade[i] = (uint8_t)(255 * (1 - std::pow(1 - .34f * (float)i / 255, .55f)));
        const double o1 = std::fmod(v1 * .050, 1.0), o2 = std::fmod(v2 * .100, 1.0); const int rows = BOT / 2;
        for (int y = 0; y < rows; ++y) { const double Y = wy(2.f * (float)y), X = wx(0), a = X * WX + Y * WY, c = -X * WY + Y * WX, da = .04 * WX, dc = -.04 * WY; uint32_t u1 = Noise::turn(a * .050 - o1), w1 = Noise::turn(c * .050), u2 = Noise::turn(a * .062 - o2), w2 = Noise::turn(c * .062); const uint32_t du1 = Noise::turn(da * .050), dw1 = Noise::turn(dc * .050), du2 = Noise::turn(da * .062), dw2 = Noise::turn(dc * .062); uint8_t *o = &ve[(size_t)(y * gw)]; double s = a * .8 + t, ds = da * .8;
            for (int x = 0; x < gw; x += 8) { const double here = .010 * std::sin(s); s += 8 * ds; uint32_t wob = Noise::turn(here); const uint32_t more = Noise::turn((.010 * std::sin(s) - here) / 8); for (int k = x; k < std::min(gw, x + 8); ++k, wob += more) { const float f = vn.at(u1, w1 + wob) + .42f * fi.at(u2, w2); o[k] = rope[std::max(0, std::min(1023, 512 + (int)(256 * f)))]; u1 += du1; w1 += dw1; u2 += du2; w2 += dw2; } } }
        for (int y = 0; y < BOT; ++y) { const int y2 = std::min(rows - 1, y >> 1), y3 = std::min(rows - 1, y2 + (y & 1)), ys = std::max(0, y2 - 7); const uint8_t *A = &ve[(size_t)(y2 * gw)], *B = &ve[(size_t)(y3 * gw)], *Z = &ve[(size_t)(ys * gw)]; const uint8_t *f = &free_[(size_t)(y * FW)], *li = &light[(size_t)(y * FW)]; const int8_t *n = &gr[(size_t)(((y * 5) & 255) << 8)]; uint32_t *o = &veil[(size_t)(y * FW)];
            for (int q = 0; q < Q; ++q) { const int a = (A[q] + B[q]) * 2, b = (A[q + 1] + B[q + 1]) * 2, zq = std::max(0, q - 3), za = Z[zq] * 4, zb = Z[zq + 1] * 4; if ((a | b | za | zb) == 0) { o[0] = o[1] = o[2] = o[3] = 0; o += 4; f += 4; li += 4; continue; }
                for (int k = 0; k < 4; ++k, ++o, ++f, ++li) { const int v = (a * (4 - k) + b * k) >> 4, z = (za * (4 - k) + zb * k) >> 4, F = *f; const uint32_t c = dust[v * F >> 8][*li >> 3], e = c >> 24, sh = shade[z * F >> 8]; if ((e | sh) == 0) { *o = 0; continue; } const uint32_t a8 = 255 - ((255 - e) * (256 - sh) >> 8), m = 204 + (uint32_t)(n[(q * 4 + k) & 255] + 128) / 5;      /* (grain only takes away, so nothing is brighter than it covers) */
                    *o = a8 << 24 | (((c & 0xff00ff) * m >> 8) & 0xff00ff) | (((c & 0x00ff00) * m >> 8) & 0x00ff00); } } }
        std::fill(veil.begin() + BOT * FW, veil.end(), 0u);
        for (auto &q : g) { const float ex = sm(0, .06f, q.age) * (1 - sm(.55f, 1.f, q.age / q.life)) * q.a, x = q.x * 100 + 750, y = 480 - q.y * 97.4f, dx = q.vx * 1.0f, dy = -q.vy * .974f; const int m = 1 + (int)std::fabs(dx); float e = ex * 1.9f / std::pow((float)m, .45f); if (y < 70) e *= .4f; if (const int c = (int)y * FW + (int)x; x > 0 && y > 0 && x < FW && y < FH) e *= .25f + .75f * (float)free_[(size_t)c] / 255;
            for (int j = 0; j <= m; ++j) { const float a = x - dx * (float)j / (float)m, b = y - dy * (float)j / (float)m; const int i = (int)a, k = (int)b; if (a < 1 || b < 1 || i > FW - 3 || k > FH - 3) continue; const float u = a - (float)i, v = b - (float)k; spark(k * FW + i, e * (1 - u) * (1 - v)); spark(k * FW + i + 1, e * u * (1 - v)); spark((k + 1) * FW + i, e * (1 - u) * v); spark((k + 1) * FW + i + 1, e * u * v); } }
    }
    void spark(int i, float e) { const uint32_t a = (uint32_t)(255 * std::min(.9f, e)); if (a < 4) return; uint32_t &o = veil[(size_t)i]; const uint32_t T = 256 - a; const uint32_t rb = ((o & 0xff00ff) * T >> 8) & 0xff00ff, ag = ((o >> 8 & 0xff00ff) * T >> 8) & 0xff00ff; o = (rb + (a << 16 | a * 196 >> 8)) + ((ag + (a << 16 | a * 224 >> 8)) << 8); }
};
}
