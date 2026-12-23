/* SPDX-License-Identifier: MPL-2.0
 * WUESTENWIND - the ney player, second engine. No samples: a real ney was taken apart note by note (measured.inc: overtones, air in
 * third octaves, how each overtone lives, how its notes begin) and is played by calculation. What makes it a person:
 * - no two notes begin alike: eleven real beginnings (level, pitch, colour, air), never the same twice in a row
 * - every overtone wanders on its own as far as it was measured to; the air never stands still
 * - bound notes pass through a moment that is neither; no two vibrato waves are alike
 * - every pitch is free (quarter tones), see maqam.h */
#pragma once
#include "room.h"
namespace ww
{
namespace alive
{
using namespace pk;
#include "measured.inc"
enum { NEY, LOW_NEY, BASS_NEY, NA };
static const char *const NAME[NA] = {"NEY", "LOW NEY", "BASS NEY"};
static const int BOTTOM[NA] = {60, 55, 48};   /* all holes closed: C4 (Dukah), G3, C3 */
constexpr int K = 40, B = 20, CB = 64, STEPS = 60;
struct Sheet { float lv[K], air[B], fl[K]; };
inline float smooth(float x) { x = clampf(x, 0, 1); return x * x * (3 - 2 * x); }
inline float height(int in, float key) { return clampf((key - BOTTOM[in]) / 36.f, 0, 1); }
/* one key's colour at one strength of breath. Longer neys: the same column, scaled */
inline void sheet(int in, float key, float dyn, Sheet &o) {
    static const float SHIFT[NA] = {0, 5, 11}; const float at = std::max(key + SHIFT[in], 62.f); int i = 0; while (i < NNEYS - 2 && NEYS[i + 1].key <= at) ++i;
    const float f = clampf((at - NEYS[i].key) / (float)(NEYS[i + 1].key - NEYS[i].key), 0, 1), low = 1 - smooth((key - BOTTOM[in]) / 12.f), hard = dyn - .7f;
    for (int k = 0; k < K; ++k) { const float n = (float)k; o.lv[k] = NEYS[i].lv[k] + (NEYS[i + 1].lv[k] - NEYS[i].lv[k]) * f + (k ? hard * std::min(14.f, 6.f + 1.6f * n) : 0); o.fl[k] = NEYS[i].fl[k] + (NEYS[i + 1].fl[k] - NEYS[i].fl[k]) * f; }
    /* the ground register blown hard, and long tubes: the first overtones step forward */
    const float g = low * (in == NEY ? 6.f * clampf(dyn - .45f, 0, 1) * 1.8f : in == LOW_NEY ? 5.f + 4 * dyn : 7.f + 5 * dyn); o.lv[1] += g; o.lv[2] += g; o.lv[3] += .8f * g; o.lv[4] += .5f * g; if (in != NEY) for (int k = 5; k < 10; ++k) o.lv[k] += .25f * g;
    const float s = SHIFT[in] / 4; for (int b = 0; b < B; ++b) { const float x = std::min(b + s, B - 1.f); const int a = std::min((int)x, B - 2); const float u = x - a; auto q = [&](const Anchor &A) { return A.air[a] + (A.air[a + 1] - A.air[a]) * u; }; o.air[b] = q(NEYS[i]) + (q(NEYS[i + 1]) - q(NEYS[i])) * f - hard * 6 + low * (b > 4 && b < 13 ? 3.f : 0.f) - (in ? .9f * std::max(0, b - 11) * (in == BASS_NEY ? 1.3f : .7f) : 0); }
    float p = 1e-9f; for (int k = 0; k < K; ++k) p += std::pow(10.f, o.lv[k] / 10); p = 10 * std::log10(p); for (float &x : o.lv) x -= p;
}
struct Bands {   /* the air: twenty third octaves from 100 Hz, each twice in a row: steep, so the top stays as dark as it was measured */
    float g[B]{}, a1[B]{}, a2[B]{}, a3[B]{}, z1[B]{}, z2[B]{}, y1[B]{}, y2[B]{}, lv[B]{}, to[B]{};
    void set(float sr) { for (int b = 0; b < B; ++b) { const float w = std::tan(PI * std::min(100.f * std::exp2(b / 3.f), sr * .4f) / sr), k = .2316f; a1[b] = 1 / (1 + w * (w + k)); a2[b] = w * a1[b]; a3[b] = w * a2[b]; g[b] = k * std::sqrt(sr / (std::min(100.f * std::exp2(b / 3.f), sr * .4f) * .2316f * PI)) * 1.7320508f; } }
    float run(float x) { float o = 0; for (int b = 0; b < B; ++b) { lv[b] += .004f * (to[b] - lv[b]); const float v3 = x - z2[b], v1 = a1[b] * z1[b] + a2[b] * v3, v2 = z2[b] + a2[b] * z1[b] + a3[b] * v3; z1[b] = 2 * v1 - z1[b]; z2[b] = 2 * v2 - z2[b]; const float w0 = v1 * .2316f, w3 = w0 - y2[b], w1 = a1[b] * y1[b] + a2[b] * w3, w2 = y2[b] + a2[b] * y1[b] + a3[b] * w3; y1[b] = 2 * w1 - y1[b]; y2[b] = 2 * w2 - y2[b]; o += (b & 1 ? -w1 : w1) * g[b] * lv[b]; }   /* neighbours would cancel where they meet: every second one turned round */ return o; }
};
struct Hall {   /* where the player stands: a dozen reflections, each a little duller. They comb the moving tone, as a room does */
    Delay d; float z[2]{}; int n[2][9]; float g[2][9];
    void init(float s) { d.init((int)(s * .12f)); static const float ms[2][9] = {{6.1f, 11.3f, 14.9f, 21.7f, 27.1f, 34.3f, 41.9f, 53.3f, 67.7f}, {7.9f, 9.7f, 17.3f, 19.9f, 29.3f, 37.1f, 46.1f, 57.7f, 71.3f}}; for (int c = 0; c < 2; ++c) for (int i = 0; i < 9; ++i) { n[c][i] = (int)(ms[c][i] * .001f * s); g[c][i] = .42f * std::exp(-ms[c][i] / 38.f) * ((i * 5 + c * 3) % 7 < 3 ? -1.f : 1.f); } }
    void run(float x, float &l, float &r) { d.push(x); float o[2]{}; for (int c = 0; c < 2; ++c) for (int i = 0; i < 9; ++i) o[c] += g[c][i] * d.tap(n[c][i]); for (int c = 0; c < 2; ++c) z[c] += .35f * (o[c] - z[c]); l = z[0]; r = z[1]; }
};
struct Walk {   /* wanders around 0 with spread 1, about hz times a second */
    float x = 0, y = 0; float step(Rng &r, float hz, float dt) { const float a = 1 - std::exp(-TAU * hz * dt); y += a * (r.bi() * 1.732f / std::sqrt(std::max(a, 1e-6f)) * 1.41f - y); x += a * 2 * (y - x); return x; } };
struct Knobs { int inst = NEY; float air = .5f, vib = .5f, vibHz = 4.7f, life = .5f, room = .3f, size = .45f, volume = .8f, legato = .5f, slide = 0, warm = .5f, inhale = .4f; bool mono = true; };
/* SLIDE: the lip leans on the old note, the fingers roll off the holes, every semitone catches a little, the new note is found from just below */
inline float slidePath(float x, float leap) { x = clampf(x, 0, 1); float y = std::pow(x, 1.25f); y = y * y * (3 - 2 * y); const float n = std::max(1.f, std::fabs(leap)); return y - (n > 1.5f ? .55f : .15f) * std::sin(TAU * y * n) / (TAU * n); }
struct Solo {
    bool on = false, gate = false, sliding = false, bound = false; int in = 0, key = 60, ch = 1, tick = 0, start = 0; uint32_t age = 0; Rng r;
    float vel = .7f, dyn = .7f, f = 262, fFrom = 262, glide = 1, glideT = .02f, x = 1, xT = .02f, leapN = 0, hand = -1, pan = 0, t = 0, tNote = 0, tRel = 0, env = 0, airEnv = 0, dip = 0, veil = 0, inc = 0, how = 1, pace = 1, lungs = 1, inhT = -1, chop = 0;
    double ph = 0; float a[K]{}, da[K]{}, c0[K]{}, s0[K]{}; Sheet from, to, now; Walk slow[K], fast[K], pSlow, pMid, pFast, lSlow, lMid, lFast, gust, tilt, aw[B / 4]; float vph = 0, vRate = 1, vDep = 1, thump = 0, thz = 0, thv = 0; Bands air; Delay tube; float tz = 0; int pipe = 1;
};
struct Players {
    static constexpr int N = 10; Solo v[N]; Knobs s; Hall hall[3]; Reverb rev; float sr = 48000, expr = 1; uint32_t clock = 0; float press[17]{}, bend[17]{}, push = 0, bendAll = 0; bool mpe = true; int still = 0, last = -1; bool clean = false;
    std::vector<float> la[2]; int lp = 0; float lg = 1, lt = 1; bool raw = false;   /* raw: no room, no limiter, for measuring */
    void prepare(float x) { sr = x; for (int i = 0; i < N; ++i) { v[i].r.s = 0x1f3du * (uint32_t)(i * 31 + 7); v[i].air.set(x); v[i].tube.init((int)(x / 18)); } for (auto &h : hall) h.init(x); rev.init(x); la[0].assign((size_t)(x * .002f), 0); la[1] = la[0]; }
    /* how hard it is blown right now: the key's velocity, the breath (expr), and pressure on the key on top */
    float blow(int ch, float vel) const { const float w = clampf(vel * expr, 0, 1), q = std::max(push, mpe && ch > 1 ? press[ch] : 0.f); return std::min(1.f, w + (1.02f - w) * q * .85f); }
    float bent(int ch) const { return bendAll + (mpe && ch > 1 ? bend[ch] : 0.f); }
    void allOff() { for (auto &p : v) p.gate = false; }
    static float way(const Solo &p) { return p.sliding ? slidePath(p.glide, p.leapN) : smooth(p.glide); }
    void lean(int in, float x) { for (auto &p : v) if (p.on && p.gate && p.in == in && p.sliding) p.hand = clampf(x, 0, 1); }
    void colour(Solo &p, bool bound) { if (bound) p.from = p.now; sheet(p.in, (float)p.key, p.dyn, p.to); { const int h = p.key - BOTTOM[p.in]; p.pipe = h < 13 ? 1 : h < 20 ? 2 : 3; } if (!bound) p.from = p.now = p.to; }
    /* cents: where the tone of the scale lies next to the key (quarter tones) */
    void noteOn(int key, float vel, int in = -1, int ch = 1, float cents = 0) {
        if (in < 0) in = s.inst; ++clock; const float hz = mtof((float)key + cents / 100); const float low = clampf(std::pow(330.f / hz, .4f), .75f, 2.2f);
        if (s.mono) for (auto &p : v) if (p.on && p.in == in && (p.gate || p.tRel < .03f) && p.inhT < 0) {
            const float now = p.fFrom * std::pow(p.f / p.fFrom, way(p)), held = p.tNote; const int leap = std::abs(key - p.key);
            p.gate = p.bound = true; p.ch = ch; p.key = key; p.vel += (vel - p.vel) * .8f; p.dyn = blow(ch, p.vel); colour(p, true); p.fFrom = now; p.f = hz; p.glide = p.x = p.tNote = 0; p.leapN = 12 * std::log2(hz / now); p.hand = -1;
            p.glideT = (.012f + .0014f * leap) * low * (.6f + .8f * s.legato); p.xT = (.030f + .003f * leap) * low * (.6f + .8f * s.legato); p.dip = std::min(1.f, .30f + .06f * leap) * (.8f + .35f * p.r.bi()); p.thump = .4f; p.sliding = s.slide > .01f;
            if (p.sliding) { float T = (.05f + .55f * s.slide * s.slide + .22f * s.slide) * (.75f + .045f * std::min(12, leap)) * (1.25f - .4f * p.vel) * (1 + .15f * p.r.bi()); if (held < .34f) T = std::min(T, .02f + held * .55f);   /* nobody slides in a fast run */ p.glideT = p.xT = T; p.dip *= .35f; p.thump = .12f; }
            return; }
        Solo *p = nullptr; for (auto &q : v) if (!q.on) { p = &q; break; }
        if (!p) { p = &v[0]; for (auto &q : v) if ((q.gate ? 1e9f : 0) + (float)q.age < (p->gate ? 1e9f : 0) + (float)p->age) p = &q; }
        /* a beginning from real life: one of those near this height, never the last one again */
        { const float at = (float)key + (in == NEY ? 0 : in == LOW_NEY ? 5 : 11); float best = 1e9f; int b = 0; for (int i = 0; i < NSTART; ++i) if (i != last) { const float d = std::fabs(START[i].key - at) * .35f + 4.f * (p->r.bi() * .5f + .5f); if (d < best) { best = d; b = i; } } p->start = last = b; }
        p->on = p->gate = true; p->bound = p->sliding = false; p->ch = ch; p->in = in; p->key = key; p->vel = vel; p->dyn = blow(ch, vel); p->f = p->fFrom = hz; p->glide = p->x = 1; p->t = p->tRel = p->tNote = p->dip = p->veil = 0; p->env = p->airEnv = 0; p->age = clock; p->tick = 0; p->hand = -1; p->lungs = 1; p->inhT = -1; p->thump = .4f;
        p->how = 1.15f - .55f * vel + .1f * p->r.bi(); p->pace = low * (1.15f - .35f * vel) * (1 + .12f * p->r.bi()); p->vph = .5f + .25f * p->r.bi(); p->pan = s.mono ? 0 : (float)((clock * 3) % 7) / 6 * 1.3f - .65f;
        std::fill(p->a, p->a + K, 0.f); std::fill(p->da, p->da + K, 0.f); colour(*p, false);
        for (int k = 0; k < K; ++k) { const float th = PI * p->r.bi(); p->c0[k] = std::cos(th); p->s0[k] = std::sin(th); } p->ph = 0;
        step(*p); }
    void noteOff(int key, int in = -1) { for (auto &p : v) if (p.on && p.gate && p.key == key && (in < 0 || p.in == in)) { p.gate = false; p.tRel = 0; } }
    void step(Solo &p) {
        const float dt = CB / sr, low = clampf(std::pow(330.f / p.f, .5f), .6f, 2.4f), life = 2 * s.life; p.t += dt; p.tNote += dt; if (!p.gate) p.tRel += dt;
        /* how this note began: the measured beginning, a little slower for deep notes, a little milder for strong ones */
        const Start &S = START[p.start]; const float u = std::min(p.t / .005f / p.pace, STEPS - 1.001f); const int i = (int)u; const float uf = u - i; auto cur = [&](const float *c) { return c[i] + (c[i + 1] - c[i]) * uf; };
        const float lift = p.t < .012f ? smooth(p.t / .012f) : 1; float sLv = cur(S.lv) * p.how, sCt = cur(S.cents) * std::min(1.f, p.how), sAir = cur(S.air) * .8f, sCol[5]; for (int g = 0; g < 5; ++g) sCol[g] = cur(S.col[g]) * .8f;
        /* the end: the top goes first, the air stays a moment longer */
        if (p.gate) { p.env = lift; p.airEnv = lift; } else { p.env -= p.env * (1 - std::exp(-dt / (.050f * std::sqrt(low)))); p.airEnv -= p.airEnv * (1 - std::exp(-dt / (.075f * std::sqrt(low)))); }
        /* vibrato from the head: comes in late, every wave its own depth and length */
        p.vph += dt * s.vibHz * p.vRate; if (p.vph >= 1) { p.vph -= 1; p.vRate = 1 + .10f * p.r.bi() * life; p.vDep = 1 + .35f * p.r.bi() * life; }
        const float sv = s.vib * smooth((p.tNote - .30f) / .9f) * smooth((p.t - .3f) / .8f) * p.vDep, vb = std::sin(TAU * p.vph) + .18f * std::sin(2 * TAU * p.vph + .7f);
        const float ls = p.lSlow.step(p.r, .7f, dt), lm = p.lMid.step(p.r, 4.f, dt), lf = p.lFast.step(p.r, 14.f, dt), ps = p.pSlow.step(p.r, .8f, dt), pm = p.pMid.step(p.r, 4.5f, dt), pf = p.pFast.step(p.r, 16.f, dt), gu = p.gust.step(p.r, 5.f, dt), tl = p.tilt.step(p.r, 2.2f, dt);
        /* from note to note */
        { const float q = p.sliding ? (.8f + .45f * p.dyn) * (p.hand >= 0 ? .65f + .9f * p.hand : 1) : 1; p.x = std::min(1.f, p.x + dt / p.xT * q); p.glide = std::min(1.f, p.glide + dt / p.glideT * q);
          const float vt = p.sliding && p.glide < 1 ? std::sqrt(std::max(0.f, std::sin(PI * p.glide))) * clampf(.4f + .07f * std::fabs(p.leapN), 0, 1) : 0; p.veil += (vt - p.veil) * (1 - std::exp(-dt / .03f)); if (p.sliding && p.glide >= .999f && p.hand < 0 && p.veil < .01f) p.sliding = false; p.dip *= std::exp(-dt / (.026f * low)); }
        const float want = blow(p.ch, p.vel); if (mpe && p.ch > 1 && p.sliding) p.hand = press[p.ch]; if (std::fabs(want - p.dyn) > .012f) { p.dyn += clampf(want - p.dyn, -.03f, .03f); sheet(p.in, (float)p.key, p.dyn, p.to); }
        const float m = smooth(p.x); for (int k = 0; k < K; ++k) { p.now.lv[k] = p.from.lv[k] + (p.to.lv[k] - p.from.lv[k]) * m; p.now.fl[k] = p.from.fl[k] + (p.to.fl[k] - p.from.fl[k]) * m; } for (int b = 0; b < B; ++b) p.now.air[b] = p.from.air[b] + (p.to.air[b] - p.from.air[b]) * m;
        p.lungs = std::max(0.f, p.lungs - dt * (.07f + .07f * p.dyn)); const float tired = clampf((.4f - p.lungs) / .4f, 0, 1);
        const float wave = life * (LIVE_LV[0] * ls + LIVE_LV[1] * lm + LIVE_LV[2] * lf) + 1.5f * sv * vb, base = -20 + 19 * p.dyn;
        const float hzNow = p.fFrom * std::pow(p.f / p.fFrom, way(p)), nyq = std::min(15000.f, sr * .42f);
        for (int k = 0; k < K; ++k) {
            const float own = life * FL * p.now.fl[k] * (k ? .55f * p.slow[k].step(p.r, 2.5f, dt) + .83f * p.fast[k].step(p.r, 13.f, dt) : 0.f); const int g = k < 3 ? k : k < 6 ? 3 : 4;
            /* the overtones do not follow the loudness of the moment, they follow the breath behind it: measured, about half as far */
            float lv = p.now.lv[k] + base + sLv * (k ? .75f : 1) + wave * (k ? .7f + .05f * std::min(k, 12) * sv : 1) + sCol[g] + own + (k ? 1.2f * life * tl * std::min(1.f, k * .2f) : 0) - 5 * p.dip * (k ? 1.3f : 1) - p.veil * (k ? 2.f + 2.4f * std::log2(1.f + k) : 1.f) - (s.warm - .5f) * 3.2f * std::log2(1.f + k) - tired * .5f * std::min(k, 6);
            const float hz = hzNow * (k + 1), e = p.gate ? p.env : std::pow(std::max(p.env, 1e-6f), 1 + .10f * k); p.da[k] = (std::pow(10.f, lv / 20) * e * clampf((nyq - hz) / 2500, 0, 1) - p.a[k]) / CB; }
        const float cents = life * (LIVE_CT[0] * ps + LIVE_CT[1] * pm + LIVE_CT[2] * pf) + 26 * sv * vb + sCt - 6 * p.dip + (p.gate ? 0 : -14 * (1 - p.env)) + p.veil * life * 6 * pm;
        p.inc = hzNow * std::exp2(cents / 1200 + bent(p.ch) / 12) / sr;
        const bool drawing = p.inhT >= 0 && p.inhT < 50; if (!p.gate && p.inhT < 0 && p.lungs < .75f && p.tRel > .07f && s.inhale > .01f) p.inhT = 0;
        const float aLv = base * .8f - 1.0f + 20 * (s.air - .5f) + sAir + life * (1.1f * gu + .6f * wave) + 4 * p.dip + 5 * p.veil + 3 * tired;   /* softer blowing: the tone falls faster than the air */
        for (int b = 0; b < B; ++b) { if (b % 4 == 0) p.aw[b / 4].step(p.r, 9.f, dt); p.air.to[b] = std::pow(10.f, (p.now.air[b] + aLv + life * 1.3f * p.aw[b / 4].x - (b > 14 ? (s.warm + .3f) * 1.1f * (b - 14) : 0)) / 20) * p.airEnv; }
        if (drawing) { p.inhT += dt; const float T = .20f + .20f * (1 - p.lungs), q = p.inhT / T, g = q < 1 ? std::sin(PI * std::pow(q, 1.35f)) : 0, w = .010f * s.inhale * (1.3f - p.lungs) * g * g; for (int b = 0; b < B; ++b) { const float c = (b - 11.f) / 3.2f; p.air.to[b] += w * std::exp(-c * c); } if (q >= 1.1f) p.inhT = 99; }
        p.chop = .30f * p.dyn * (1 - height(p.in, (float)p.key));
        if (!p.gate && !(p.inhT >= 0 && p.inhT < 50) && p.tRel > .15f && p.airEnv < 3e-4f) p.on = false; }
    float tick(Solo &p) {
        if (++p.tick >= CB) { p.tick = 0; step(p); if (!p.on) return 0; }
        p.ph += p.inc; if (p.ph >= 1) p.ph -= 1; const float w = TAU * (float)p.ph, c1 = std::cos(w), s1 = std::sin(w); float c = c1, sn = s1, o = 0;
        for (int k = 0; k < K; ++k) { p.a[k] += p.da[k]; o += p.a[k] * (c * p.c0[k] - sn * p.s0[k]); const float cn = c * c1 - sn * s1; sn = sn * c1 + c * s1; c = cn; }
        /* the air rings in the tube it goes through: the whole one, also under an overblown note */
        const float n = p.r.bi(); p.tz += .55f * (p.tube.read(std::max(2.f, (float)p.pipe / std::max(p.inc, 1e-5f) - 1.4f)) - p.tz); const float in = n + .62f * p.tz; p.tube.push(in); const float q = p.air.run(in) * (1 + p.chop * c1);
        p.thump *= .9988f; p.thv += p.thump * n * .02f - p.thz * .0011f - p.thv * .02f; p.thz += p.thv;   /* fingers on the holes */
        return o * 1.414f + q + p.thz * .012f * p.vel; }
    /* measured on the real player: level (dB) and pitch (cents), slow / as fast as a vibrato / flutter. FL: share of the overtones' life that is not air */
    static constexpr float LIVE_LV[3] = {1.35f, 1.5f, 1.1f}, LIVE_CT[3] = {3.4f, 11.f, 2.6f}, FL = .75f;
    void render(float *L, float *R, int n) {
        bool any = false; for (auto &p : v) any |= p.on; if (any) still = 0; else if (still > (int)(sr * .4f)) { if (!clean) { rev.clear(); for (auto &h : hall) { std::fill(h.d.b.begin(), h.d.b.end(), 0.f); h.z[0] = h.z[1] = 0; } std::fill(la[0].begin(), la[0].end(), 0.f); std::fill(la[1].begin(), la[1].end(), 0.f); clean = true; } std::fill(L, L + n, 0.f); std::fill(R, R + n, 0.f); return; }
        clean = false; rev.set(sr, s.size, .25f, .5f, .34f); const float dry = std::cos(s.room * PI / 2), wet = std::sin(s.room * PI / 2);
        for (int i = 0; i < n; ++i) { float l = 0, r = 0, g[3]{};
            for (int j = 0; j < N; ++j) if (v[j].on) { float x = tick(v[j]); if (!std::isfinite(x)) { v[j] = Solo(); v[j].air.set(sr); v[j].tube.init((int)(sr / 18)); v[j].r.s = 77u + (uint32_t)j; x = 0; } l += x * std::sqrt(.5f * (1 - v[j].pan)); r += x * std::sqrt(.5f * (1 + v[j].pan)); g[j % 3] += x; }
            if (raw) { L[i] = l; R[i] = r; continue; }
            float el = 0, er = 0; for (int h = 0; h < 3; ++h) { float a, b; hall[h].run(g[h], a, b); if (h & 1) std::swap(a, b); el += a; er += b; }
            l += el * (.4f + s.room); r += er * (.4f + s.room); float wl, wr; rev.run(l, r, wl, wr, 1); l = (l * dry + wl * wet) * s.volume; r = (r * dry + wr * wet) * s.volume;
            const float pk = std::max(std::fabs(l), std::fabs(r)), need = pk > .7f ? .7f / pk : 1; lt = need < lt ? need : lt + (1 - lt) * .00008f; lg += (lt - lg) * .035f; const float ol = la[0][(size_t)lp], orr = la[1][(size_t)lp]; la[0][(size_t)lp] = l; la[1][(size_t)lp] = r; if (++lp >= (int)la[0].size()) lp = 0; L[i] = ol * lg; R[i] = orr * lg; if (std::fabs(L[i]) + std::fabs(R[i]) > 2e-6f) still = 0; else ++still; } }
};
}
}
