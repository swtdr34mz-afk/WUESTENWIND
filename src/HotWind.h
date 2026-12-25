/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WUESTENWIND) */
/* The wind on the panel, live. Two layers that lie over the still picture: SAND that travels over the cracked clay, fills the cracks and leaves them
 * again (its light computed anew each time, with the same low sun), and the VEIL, ropes and grains of sand in flight. Always the same size,
 * whatever the window's, so it costs the same everywhere; nothing of it runs while the air is still. The full model is tools/design/heat_wind.cpp. No JUCE here. */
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
    static constexpr int FW = 1500, FH = 960, W = 750, H = 480, Q = 375, TOP = 84, BOT = 700;      /* the layers; half of it; where there is ground (rows) */
    static constexpr float WX = .955f, WY = -.296f, ZLO = -.5f, ZSPAN = .8f;
    /* from the pictures: at half size the resting sand (height, slopes, sun, sky, height of the clay plates, how dark the picture's edges are); at full size the clay's height, where ground is, how freely sand flies there, how bright it is there, the small bumps and grains of resting sand */
    std::vector<float> zs, gx, gy, sun, sky, plate, vig; std::vector<uint8_t> zc, ground, free_, light, fine;
    Noise n1, n2, vn, fi; std::vector<int8_t> bump; std::vector<float> dg, sx, sy, w0, ph0, ra0, S; std::vector<uint32_t> col, sand, veil; std::vector<int8_t> gr; std::vector<uint8_t> ve; std::vector<Grain> g; Dice r;
    float gust = 0; double gone = 0, t = 0, v1 = 0, v2 = 0; float L[3] { -.80f, .47f, .37f }; uint32_t lutC[64][32]; uint32_t dust[256][32]; bool ready = false;
    static float wx(float fx) { return (fx - 750) * .01f; } static float wy(float fy) { return (480 - fy) * .01027f; }
    void start()
    {
        n1.make(8, 8, 6, 6, 11, 3); n2.make(8, 8, 6, 6, 1213, 3); vn.make(9, 10, 4, 22, 977, 5); fi.make(9, 10, 24, 160, 71, 3);
        dg.assign((size_t)((Q + 2) * (H / 2 + 2)), 0); w0 = sx = sy = dg; ph0.assign((size_t)(W * H), 0); ra0 = S = ph0; col.assign((size_t)(W * H), 0); sand.assign((size_t)(FW * (BOT - TOP)), 0); veil.assign((size_t)(FW * FH), 0); ve.assign((size_t)((Q + 2) * H), 0); gr.resize(65536); for (auto &x : gr) x = (int8_t)std::lround(127 * r.b());
        for (int y = 0; y < H / 2 + 2; ++y) for (int x = 0; x < Q + 2; ++x) { const float X = wx(4.f * (float)x), Y = wy(4.f * (float)y), a = X * WX + Y * WY, c = -X * WY + Y * WX; w0[(size_t)(y * (Q + 2) + x)] = .35f * n2.at(a * .05f, c * .05f); }
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { const float X = wx(2.f * (float)x), Y = wy(2.f * (float)y), a = X * WX + Y * WY; const size_t i = (size_t)(y * W + x); ph0[i] = (a * 6.2831853f / .150f + 5.5f * n1.at(X * .07f, Y * .07f) + 2.2f * n2.at(X * .16f, Y * .16f)) / 6.2831853f; ra0[i] = .20f * (.45f + .55f * sm(-.3f, .3f, n2.at(X * .04f + .4f, Y * .04f))); }
        static const float ALB[3] = {.72f, .305f, .105f}, SU[3] = {3.845f, 2.307f, 1.113f}, SK[3] = {.150f, .080f, .062f}, FL[3] = {2.9f, 1.36f, .46f};
        for (int i = 0; i < 64; ++i) for (int j = 0; j < 32; ++j) { int c[3]; const float l = (float)i / 63, h = (float)j / 31 * 1.3f; for (int k = 0; k < 3; ++k) c[k] = (int)(255 * tone(ALB[k] * (l * l * SU[k] + h * SK[k]))); lutC[i][j] = argb(255, c[0], c[1], c[2]); }
        /* sand in the air over a dark or a bright ground, by how much of it and how much sun: what it adds, and (the red) what it hides */
        for (int i = 0; i < 256; ++i) for (int j = 0; j < 32; ++j) { const float a = .40f * (float)i / 255, li = .16f + .80f * ((float)j + .5f) / 32; int c[3]; for (int k = 0; k < 3; ++k) c[k] = (int)(255 * tone(FL[k] * li * a) * sm(0, .02f, a)); dust[i][j] = argb(c[0], c[0], std::min(c[0], c[1]), std::min(c[0], c[2])); }
        bump.resize((size_t)(FW * FH)); for (size_t i = 0; i < bump.size(); ++i) { const float q = ((float)fine[i] / 255 * .8f + .6f - 1) * 2 + .22f * r.b(); bump[i] = (int8_t)std::lround(127 * cl(q, -1, 1)); }
        ready = true;
    }
    void step(float dt, float to)
    {
        gust += (to - gust) * (1 - std::exp(-dt / (to > gust ? .22f : .75f))); t += dt; gone += dt * (.10f + 1.5f * gust) * .38f * cl(gust * 12, 0, 1); v1 += dt * (1.1f + 6.5f * gust); v2 += dt * (.8f + 5.f * gust);
        const int born = (int)(dt * 8000 * gust * gust + dt * 60 * std::min(1.f, gust * 10) + r.u() * .99f);
        for (int k = 0; k < born && g.size() < 4200; ++k) { Grain q; const bool edge = r.u() < .35f; q.x = edge ? -7.9f : -7.8f + 15.6f * r.u(); q.y = -4.9f + 9.9f * r.u(); if (vn.at((q.x * WX + q.y * WY) * .05f - (float)std::fmod(v1 * .05, 1.0), (-q.x * WY + q.y * WX) * .05f) < .02f + .22f * r.b()) continue;
            const float v = (.7f + 7.f * gust) * (.55f + .7f * r.u()); q.vx = WX * v; q.vy = WY * v + .25f * r.b() * v; q.life = .25f + .8f * r.u(); q.age = 0; q.a = .3f + .7f * r.u() * r.u(); g.push_back(q); }
        for (size_t k = 0; k < g.size();) { Grain &q = g[k]; q.age += dt; if (q.age > q.life || q.x > 8) { q = g.back(); g.pop_back(); continue; } q.vy += dt * 5 * gust * n2.at(q.x * .1f - (float)std::fmod(t * .3, 1.0), q.y * .1f); q.x += q.vx * dt; q.y += q.vy * dt; ++k; }
    }
    /* the ground */
    void makeSand()
    {
        const int gw = Q + 2; const double o1 = std::fmod(gone * .045, 1.0), o2 = std::fmod(gone * .115, 1.0);
        for (int y = TOP / 4; y <= BOT / 4 + 1; ++y) { const float Y = wy(4.f * (float)y); for (int x = 0; x < gw; ++x) { const float X = wx(4.f * (float)x), a = X * WX + Y * WY, c = -X * WY + Y * WX, w = w0[(size_t)(y * gw + x)];
            const float p = n1.at(Noise::turn((double)a * .045 - o1 + (double)w * .12), Noise::turn((double)c * .085 + (double)w * .2)), q = n2.at(Noise::turn((double)a * .10 - o2), Noise::turn((double)c * .17 + .3)); dg[(size_t)(y * gw + x)] = .50f * sm(-.12f, .75f, p + .45f * q) - .27f; } }
        for (int y = TOP / 4; y <= BOT / 4 + 1; ++y) { const int u = std::max(TOP / 4, y - 1), d = std::min(BOT / 4 + 1, y + 1); const float *a = &dg[(size_t)(y * gw)], *b = &dg[(size_t)(u * gw)], *c = &dg[(size_t)(d * gw)]; float *p = &sx[(size_t)(y * gw)], *q = &sy[(size_t)(y * gw)]; const float ky = -1.15f * 24.3f / (float)(d - u);
            for (int x = 1; x < gw - 1; ++x) p[x] = (a[x + 1] - a[x - 1]) * (1.15f * 12.5f);
            p[0] = p[1]; p[gw - 1] = p[gw - 2];
            for (int x = 0; x < gw; ++x) q[x] = (c[x] - b[x]) * ky; }
        const float run = (float)std::fmod(gone * 5.5 / 6.2831853, 1.0); static const auto wave = [] { std::vector<float> w(1024); for (int i = 0; i < 1024; ++i) { const float p = (float)i * 6.2831853f / 1024; w[(size_t)i] = std::sin(p + .55f * std::sin(p)); } return w; }();
        for (int y = TOP / 2; y < BOT / 2; ++y) {
            const int y4 = y >> 1; const size_t at = (size_t)(y4 * gw); const float fy = .5f * (float)(y & 1); float gA[3] { 0, 0, 0 }, gB[3] { 0, 0, 0 };      /* the coarse grid along this row, two pixels a cell */
            auto cell = [&](int x4, float *o) { const size_t i = at + (size_t)x4; o[0] = dg[i] + (dg[i + (size_t)gw] - dg[i]) * fy; o[1] = sx[i] + (sx[i + (size_t)gw] - sx[i]) * fy; o[2] = sy[i] + (sy[i + (size_t)gw] - sy[i]) * fy; }; cell(0, gB);
            for (int x = 0; x < W; ++x) {
                if (!(x & 1)) { std::memcpy(gA, gB, sizeof gA); cell((x >> 1) + 1, gB); }
                const size_t i = (size_t)(y * W + x); const float fx = .5f * (float)(x & 1), s = zs[i] + gA[0] + (gB[0] - gA[0]) * fx; S[i] = s; const float high = s - plate[i] + .30f, v = vig[i]; uint32_t c;
                if (high < -.02f) c = lutC[3][(int)(20 * cl(sky[i] * v, 0, 1.3f))];      /* deep in a crack */
                else {
                    float ph = ph0[i] - run; ph -= std::floor(ph); const float rp = wave[(size_t)(ph * 1024) & 1023] * ra0[i] * cl((high - .1f) * 5, 0, 1);
                    const float nx = gx[i] - (gA[1] + (gB[1] - gA[1]) * fx) - rp * WX, ny = gy[i] - (gA[2] + (gB[2] - gA[2]) * fx) - rp * WY, q = 1 / std::sqrt(nx * nx + ny * ny + 1), lam = std::max(0.f, (nx * L[0] + ny * L[1] + L[2]) * q) * sun[i] * (1 - .92f * sm(.015f, .11f, plate[i] - s)), hemi = sky[i] * (.55f + .45f * q);
                    c = lutC[(int)(63 * std::sqrt(std::min(1.f, lam * v)))][(int)(31 * cl(hemi * v / 1.3f, 0, 1))]; }
                col[i] = c; } }
        /* at full size: the rough edge against the clay, grain by grain */
        for (int y = TOP; y < BOT; ++y) {
            const int y2 = y >> 1, y3 = std::min(BOT / 2 - 1, y2 + (y & 1)); const float *A = &S[(size_t)(y2 * W)], *B = &S[(size_t)(y3 * W)]; const uint32_t *C = &col[(size_t)(y2 * W)], *D = &col[(size_t)(y3 * W)]; uint32_t *o = &sand[(size_t)((y - TOP) * FW)]; const uint8_t *z = &zc[(size_t)(y * FW)], *m = &ground[(size_t)(y * FW)]; const int8_t *n = &bump[(size_t)(y * FW)];
            for (int x = 0; x < FW; ++x) {
                if (m[x] < 3) { o[x] = 0; continue; }
                const int x2 = x >> 1, x3 = std::min(W - 1, x2 + (x & 1)); const float s = .25f * (A[x2] + A[x3] + B[x2] + B[x3]), q = (float)n[x] * (1.f / 127), over = s - (ZLO + ZSPAN / 255 * (float)z[x]) + .024f * q; if (over < -.012f) { o[x] = 0; continue; }
                const float al = over > .030f ? 1.f : (over + .012f) * (1 / .042f); const int a = (int)(al * al * (3 - 2 * al) * (float)m[x]); if (a < 2) { o[x] = 0; continue; }
                const float e = over > .06f ? 0.f : 1 - cl(over * 16.7f, 0, 1), g = (float)a * (1 + .26f * q) * (256.f / 255); const uint32_t kr = (uint32_t)(g * (1 - .10f * e)), kg = (uint32_t)(g * (1 - .30f * e)), A8 = (uint32_t)a;      /* thin at its rim: redder */
                auto mean = [](uint32_t p, uint32_t u) { return (p & u) + (((p ^ u) & 0xfefefefeu) >> 1); }; const uint32_t c = mean(mean(C[x2], C[x3]), mean(D[x2], D[x3])); o[x] = A8 << 24 | std::min((c >> 16 & 255) * kr >> 8, A8) << 16 | std::min((c >> 8 & 255) * kg >> 8, A8) << 8 | std::min((c & 255) * kg >> 8, A8); } }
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
        for (auto &q : g) { const float ex = sm(0, .06f, q.age) * (1 - sm(.55f, 1.f, q.age / q.life)) * q.a, x = q.x * 100 + 750, y = 480 - q.y * 97.4f, dx = q.vx * 1.0f, dy = -q.vy * .974f; const int m = 1 + (int)std::fabs(dx); float e = ex * 1.9f / std::pow((float)m, .45f); if (y > 660) e *= .55f; if (y < 70) e *= .4f;
            for (int j = 0; j <= m; ++j) { const float a = x - dx * (float)j / (float)m, b = y - dy * (float)j / (float)m; const int i = (int)a, k = (int)b; if (a < 1 || b < 1 || i > FW - 3 || k > FH - 3) continue; const float u = a - (float)i, v = b - (float)k; spark(k * FW + i, e * (1 - u) * (1 - v)); spark(k * FW + i + 1, e * u * (1 - v)); spark((k + 1) * FW + i, e * (1 - u) * v); spark((k + 1) * FW + i + 1, e * u * v); } }
    }
    void spark(int i, float e) { const uint32_t a = (uint32_t)(255 * std::min(.9f, e)); if (a < 4) return; uint32_t &o = veil[(size_t)i]; const uint32_t T = 256 - a; const uint32_t rb = ((o & 0xff00ff) * T >> 8) & 0xff00ff, ag = ((o >> 8 & 0xff00ff) * T >> 8) & 0xff00ff; o = (rb + (a << 16 | a * 118 >> 8)) + ((ag + (a << 16 | a * 208 >> 8)) << 8); }
};
}
