/* SPDX-License-Identifier: MPL-2.0
 * WUESTENWIND - the ney player. No samples. Grown from PUSTEKUCHEN's solo engine: 48 overtones that each live on their own,
 * and air that goes through the same tube. What makes it a ney:
 * - three registers (ground, octave, twelfth): husky and hollow below, clear in the middle, thin and bright on top
 * - in the upper registers the breath still rings at the WHOLE tube (half / a third of the note): the ghost under the tone
 * - an oblique edge: a lot of air, a husky start that catches the octave first, a wide vibrato from the head
 * - every pitch is free (quarter tones), see maqam.h */
#pragma once
#include "room.h"
namespace ww
{
namespace alive
{
#include "measured.inc"
#include "tube.inc"
using namespace pk;
enum { NEY, LOW_NEY, BASS_NEY, NA };
static const int BOTTOM[NA] = {60, 55, 48};   /* all holes closed: C4 (Dukah), G3, C3 */
static const char *const NAME[NA] = {"NEY", "LOW NEY", "BASS NEY"};
constexpr int K = 48, CB = 64;
struct Sheet { float lv[K], ph[K], air[6]; };
inline void look(const Anchor *a, int n, float key, float dyn, Sheet &o) {
    auto at = [&](int i, int d, int k) { auto g = [&](int j) { j = std::max(0, std::min(n - 1, j)); return a[j].lv[d][k]; }; return .6f * g(i) + .2f * g(i - 1) + .2f * g(i + 1); };
    int i = 0; while (i < n - 2 && a[i + 1].key <= key) ++i;
    float f = clampf((key - a[i].key) / (float)(a[i + 1].key - a[i].key), 0, 1);
    for (int k = 0; k < K; ++k) {
        float s = at(i, 0, k) * (1 - f) + at(i + 1, 0, k) * f, l = at(i, 1, k) * (1 - f) + at(i + 1, 1, k) * f;
        o.lv[k] = s + (l - s) * dyn; o.ph[k] = f < .5f ? a[i].ph[k] : a[i + 1].ph[k]; }
    for (int b = 0; b < 6; ++b) { float s = a[i].air[0][b] * (1 - f) + a[i + 1].air[0][b] * f, l = a[i].air[1][b] * (1 - f) + a[i + 1].air[1][b] * f; o.air[b] = s + (l - s) * dyn; }
}
/* one instrument's colour. The deep ones have no recordings: their column is the same, longer */
/* 0 = the bottom note (all keys closed, lips wide open, slow air), 1 = the top (small lips, fast air) */
inline float height(int in, float key) { return clampf((key - BOTTOM[in]) / 36.f, 0, 1); }
/* 1 = ground, 2 = the octave, 3 = the twelfth. The break is not a wall: a few keys belong to both */
inline float reg2(int in, float key) { float x = clampf((key - BOTTOM[in] - 11.f) / 3.f, 0, 1); return x * x * (3 - 2 * x); }
inline float reg3(int in, float key) { float x = clampf((key - BOTTOM[in] - 18.f) / 3.f, 0, 1); return x * x * (3 - 2 * x); }
inline int tubes(int in, float key) { return key < BOTTOM[in] + 12.5f ? 1 : key < BOTTOM[in] + 19.5f ? 2 : 3; }
inline void sheet(int in, float key, float dyn, Sheet &o) {
    Sheet b;
    auto mix = [&](float w) { for (int k = 0; k < K; ++k) o.lv[k] += (b.lv[k] - o.lv[k]) * w; for (int k = 0; k < 6; ++k) o.air[k] += (b.air[k] - o.air[k]) * w; };
    auto tube = [&](const Anchor *a, int n, float w) { float air[6]; std::memcpy(air, o.air, sizeof air); look(a, n, key, dyn, b); mix(w); std::memcpy(o.air, air, sizeof air); };
    auto tilt = [&](float db) { for (int k = 0; k < K; ++k) o.lv[k] += db * std::log2(1.f + k); };
    const float shift = in == NEY ? 0.f : in == LOW_NEY ? 5.f : 11.f, r2 = reg2(in, key), r3 = reg3(in, key), r1 = 1 - r2;
    look(FLT, NFLT, std::max(60.f, key + shift), dyn * .95f, o);
    if (in == BASS_NEY) tube(TBA, NTBA, .4f); else tilt(-.3f);
    /* ground register: the edge splits the air off centre, the first overtones stand as high as the note itself */
    static const float G[8] = {-3.5f, 5.5f, 4.f, 5.f, 3.f, 3.f, 1.5f, 1.f};
    for (int k = 0; k < 8; ++k) o.lv[k] += G[k] * r1 * (.55f + .45f * dyn) * (in == BASS_NEY ? .8f : 1.f);
    o.lv[1] += 3.f * r2 * (1 - r3) * (.4f + .6f * dyn); o.lv[2] += 4.f * r2 * (1 - .5f * r3); o.lv[3] += 2.f * r2;
    for (int k = 4; k < K; ++k) o.lv[k] -= 2.5f * r3;   /* the top must not bite */
    static const float A[3][6] = {{5, 8, 8.5f, 6, 0, -8}, {3, 5, 6, 5, 1, -7}, {1, 3, 4, 3, 0, -8}};
    for (int k = 0; k < 6; ++k) o.air[k] += A[0][k] * r1 + A[1][k] * (r2 - r3) + A[2][k] * r3 - (in == BASS_NEY ? 1.5f * std::max(0, k - 1) : 0);
    float s = 1e-9f; for (int k = 0; k < K; ++k) s += std::pow(10.f, o.lv[k] / 10); s = 10 * std::log10(s); for (int k = 0; k < K; ++k) o.lv[k] -= s;
}
struct Band { float g = 0, k = 1, z1 = 0, z2 = 0; void set(float hz, float sr) { g = std::tan(PI * std::min(hz, sr * .4f) / sr); k = 1.0f; } float run(float x) { float hp = (x - (g + k) * z1 - z2) / (1 + g * (g + k)), bp = g * hp + z1; z1 = g * hp + bp; float lp = g * bp + z2; z2 = g * bp + lp; return bp; } };
struct Solo {
    bool on = false, gate = false; int in = 0, key = 60; float vel = .7f, f = 262, fFrom = 262, glide = 1, glideT = .02f, t = 0, tRel = 0, tNote = 0, env = 0, pan = 0; uint32_t age = 0;
    double ph = 0; float a[K]{}, da[K]{}, c0[K]{}, s0[K]{}, w1[K]{}, w2[K]{}, slope[K]{}, pk[K]{}, lag[K]{}; Sheet from, to; float x = 1, xT = .02f;
    float vph = 0, vRate = 1, vDep = 1, slow = 0, slowTo = 0, mid = 0, jit = 0, jit2 = 0, ag[6]{}, inc = 0, press = 0, dip = 0, chiff = 0, thump = 0, thz = 0, thv = 0, curDyn = .7f; float pulse = .1f, aw[6]{}, af[6]{}, gust = 0, gustTo = 0, pre = 0, tongue = 0, lungs = 1, leapUp = 0, inh = 0, inhT = -1, hand = -1, veil = 0, leapN = 0; float husk = 1; int pipe = 1; bool sliding = false; int att = 0, ch = 1; int tick = 0; Band bd[6]; Delay tube; float tl = 0, breathIn = 0, bz = 0; Rng r;
};
struct Hall {   /* where the player stands: a dozen reflections, each a little duller. They comb the moving tone, as a room does */
    Delay d; float z[2]{}; int n[2][9]; float g[2][9]; float sr = 48000;
    void init(float s) { sr = s; d.init((int)(s * .12f)); static const float ms[2][9] = {{6.1f, 11.3f, 14.9f, 21.7f, 27.1f, 34.3f, 41.9f, 53.3f, 67.7f}, {7.9f, 9.7f, 17.3f, 19.9f, 29.3f, 37.1f, 46.1f, 57.7f, 71.3f}}; for (int c = 0; c < 2; ++c) for (int i = 0; i < 9; ++i) { n[c][i] = (int)(ms[c][i] * .001f * s); g[c][i] = .42f * std::exp(-ms[c][i] / 38.f) * ((i * 5 + c * 3) % 7 < 3 ? -1.f : 1.f); } }
    void run(float x, float &l, float &r) { d.push(x); float o[2]{}; for (int c = 0; c < 2; ++c) for (int i = 0; i < 9; ++i) o[c] += g[c][i] * d.tap(n[c][i]); for (int c = 0; c < 2; ++c) z[c] += .35f * (o[c] - z[c]); l = z[0]; r = z[1]; }
};
struct Knobs { int inst = NEY; float air = .5f, vib = .5f, vibHz = 4.7f, life = .5f, room = .3f, size = .45f, volume = .8f, legato = .5f, slide = 0, warm = .5f, inhale = .4f, near_ = .5f; bool mono = true; };
/* SLIDE: how a wind player slides, not how a synth does. 0..1 along the way -> how far the pitch is.
 * First the lip leans on the old note, then the fingers roll off the holes; every semitone on the way catches a little,
 * and the new note is found from just below, not hit. */
inline float slidePath(float x, float leap) {
    x = clampf(x, 0, 1); float y = std::pow(x, 1.25f); y = y * y * (3 - 2 * y); const float n = std::max(1.f, std::fabs(leap));
    return y - (n > 1.5f ? .55f : .15f) * std::sin(TAU * y * n) / (TAU * n); }
struct Players {
    static constexpr int N = 10; Solo v[N]; Knobs s; Hall hall[3]; Reverb rev; float sr = 48000, expr = 1; uint32_t clock = 0; float press[17]{}, bend[17]{}, push = 0, bendAll = 0; bool mpe = true; int still = 0; bool clean = false;
    std::vector<float> la[2]; int lp = 0; float lg = 1, lt = 1;
    void prepare(float x) { sr = x; for (int i = 0; i < N; ++i) { v[i].r.s = 0x1f3du * (uint32_t)(i * 31 + 7); v[i].tube.init((int)(x / 14)); static const float hz[6] = {250, 500, 1000, 2000, 4000, 7600}; for (int b = 0; b < 6; ++b) v[i].bd[b].set(hz[b], x); } for (auto &h : hall) h.init(x); rev.init(x); la[0].assign((int)(x * .002f), 0); la[1] = la[0]; }
    void colour(Solo &p, bool bound) {
        if (bound) { float m = smooth(p.x); for (int k = 0; k < K; ++k) p.from.lv[k] = p.from.lv[k] + (p.to.lv[k] - p.from.lv[k]) * m; for (int b = 0; b < 6; ++b) p.from.air[b] += (p.to.air[b] - p.from.air[b]) * m; }
        sheet(p.in, (float)p.key, p.curDyn, p.to); p.pipe = tubes(p.in, (float)p.key);
        Rng q; q.s = 7919u * (uint32_t)(p.key * 8 + p.in + 1); for (int i = 0; i < 6; ++i) q.bi();
        for (int k = 0; k < K; ++k) { p.pk[k] = q.bi() * std::min(2.2f, .35f * k); if (!bound) { { float h = height(p.in, (float)p.key), lowS = std::min(5.2f, 1 + 1.35f * k), hiS = std::min(3.f, 1.6f + .3f * k); p.slope[k] = k == 0 ? 1 : lowS + (hiS - lowS) * clampf(h * 2.6f, 0, 1) + p.r.bi() * .9f; } p.lag[k] = p.r.bi() * .09f; } }
    }
    /* how hard it is blown right now: the key's velocity, the breath (expr), and pressure on the key on top */
    float blow(int ch, float vel) const { float v = clampf(vel * expr, 0, 1), q = std::max(push, mpe && ch > 1 ? press[ch] : 0.f); return v + (1.02f - v) * q * .85f > 1 ? 1.f : v + (1.02f - v) * q * .85f; }
    float bent(int ch) const { return bendAll + (mpe && ch > 1 ? bend[ch] : 0.f); }
    void allOff() { for (auto &p : v) p.gate = false; }
    static float way(const Solo &p) { return p.sliding ? slidePath(p.glide, p.leapN) : smooth(p.glide); }
    /* like leaning into the next key on an MPE keyboard: the pressure hurries or holds back the slide (0..1), it never stops on the way */
    void lean(int in, float x) { for (auto &p : v) if (p.on && p.gate && p.in == in && p.sliding) p.hand = clampf(x, 0, 1); }
    static float smooth(float x) { x = clampf(x, 0, 1); return x * x * (3 - 2 * x); }
    /* cents: where the tone of the scale lies next to the key (quarter tones) */
    void noteOn(int key, float vel, int in = -1, int ch = 1, float cents = 0) {
        if (in < 0) in = s.inst; ++clock; const float hz = mtof((float)key + cents / 100);
        if (s.mono) for (auto &p : v) if (p.on && p.in == in && (p.gate || p.tRel < .03f) && p.inhT < 0) {
            float now = p.fFrom * std::pow(p.f / p.fFrom, way(p)); int leap = std::abs(key - p.key);
            const float held = p.tNote; p.gate = true; p.ch = ch; p.key = key; p.vel += (vel - p.vel) * .8f; p.curDyn = blow(ch, p.vel); colour(p, true); p.fFrom = now; p.f = hz; p.glide = 0; p.x = 0; p.tNote = 0;
            float low = clampf(std::pow(262.f / hz, .4f), .7f, 2.4f); p.glideT = (.010f + .0011f * leap) * low * (.6f + .8f * s.legato); p.xT = (.030f + .0025f * leap) * low * (.6f + .8f * s.legato); p.dip = std::min(1.f, .35f + .06f * leap) * (.75f + .35f * p.r.bi()); p.thump = .5f; p.leapUp = clampf((float)(hz > now ? leap : -leap) / 7.f, -1.6f, 1.6f); p.gustTo = p.r.bi(); p.leapN = 12 * std::log2(hz / now); p.sliding = s.slide > .01f; p.hand = -1;
            if (p.sliding) { float T = (.05f + .55f * s.slide * s.slide + .22f * s.slide) * (.75f + .045f * std::min(12, leap)) * (1.25f - .4f * p.vel) * (1 + .12f * p.r.bi()); p.glideT = T; p.xT = T; if (held < .34f) { T = std::min(T, .02f + held * .55f); p.glideT = p.xT = T; }   /* nobody slides in a fast run */ p.dip *= .3f; p.thump = .15f; p.leapUp *= .4f; }
            return; }
        Solo *p = nullptr; for (auto &q : v) if (!q.on) { p = &q; break; }
        if (!p) { p = &v[0]; for (auto &q : v) if ((q.gate ? 1e9f : 0) + (float)q.age < (p->gate ? 1e9f : 0) + (float)p->age) p = &q; }
        p->on = p->gate = true; p->ch = ch; p->hand = -1; p->sliding = false; p->veil = 0; p->in = in; p->key = key; p->vel = vel; p->curDyn = blow(ch, vel); p->f = p->fFrom = hz; p->glide = p->x = 1; p->t = p->tRel = p->tNote = 0; p->env = 0; p->age = clock; p->ph = 0; p->tick = 0; p->dip = 0; p->chiff = .75f + .35f * p->r.bi(); p->leapUp = 0; p->lungs = 1; p->inhT = -1; p->inh = 0; { float u = p->r.bi() * .5f + .5f; p->att = p->vel > .78f ? 0 : u < .45f ? 1 : u < .8f ? 0 : 2; } /* t, d, h: three ways to start a note */ p->pre = (p->att == 2 ? .055f : p->att == 1 ? .030f : .018f) * std::sqrt(clampf(262.f / hz, .5f, 4.f)) ; p->thump = .5f; p->husk = std::max(0.f, .7f + .6f * p->r.bi()); p->vph = .25f * p->r.bi() + .5f; p->pan = s.mono ? 0 : (float)((clock * 3) % 7) / 6 * 1.3f - .65f;
        std::fill(p->a, p->a + K, 0.f); std::fill(p->da, p->da + K, 0.f); std::fill(p->ag, p->ag + 6, 0.f); p->tube.clear(); p->tl = p->press = 0;
        colour(*p, false); p->from = p->to;
        for (int k = 0; k < K; ++k) { p->w1[k] = p->r.bi() * 1.5f; p->w2[k] = 0; float th = p->to.ph[k]; p->c0[k] = std::cos(th); p->s0[k] = std::sin(th); }
        step(*p); }
    void noteOff(int key, int in = -1) { for (auto &p : v) if (p.on && p.gate && p.key == key && (in < 0 || p.in == in)) { p.gate = false; p.tRel = 0; } }
    void step(Solo &p) {
        const float dt = CB / sr; constexpr bool reed = false; p.t += dt; p.tNote += dt; if (!p.gate) p.tRel += dt; const bool speaks = p.t >= p.pre; const float H = height(p.in, (float)p.key);
        const float low = clampf(std::pow(262.f / p.f, .5f), .55f, 2.6f), life = .4f + 1.2f * s.life;
        /* the breath */
        float rise = (reed ? .034f : .055f) * low * (1.7f - 1.1f * p.vel);
        if (p.gate && !speaks) p.env *= .9f; else if (p.gate) p.env += (1 - p.env) * (1 - std::exp(-dt / rise)); else p.env -= p.env * (1 - std::exp(-dt / ((reed ? .028f : .045f) * std::sqrt(low))));
        if (p.r.bi() > 1 - 2 * dt * 1.8f) p.slowTo = p.r.bi(); p.slow += (p.slowTo - p.slow) * (1 - std::exp(-dt / .3f));
        p.mid += p.r.bi() * .22f - p.mid * dt * 24; p.jit += p.r.bi() * .20f - p.jit * dt * 30; p.jit2 += p.r.bi() * .05f - p.jit2 * dt * 2;
        /* vibrato: from the belly, comes in late, every wave its own depth and length */
        p.vph += dt * s.vibHz * p.vRate; if (p.vph >= 1) { p.vph -= 1; p.vRate = 1 + .09f * p.r.bi() * life; p.vDep = 1 + .30f * p.r.bi() * life; }
        float vin = smooth((p.tNote - .22f) / .7f) * smooth((p.t - .25f) / .8f), sv = s.vib * vin * p.vDep, vb = std::sin(TAU * p.vph) + .18f * std::sin(2 * TAU * p.vph + .7f);
        /* the colour glides from note to note */
        if (false) {} else { float push = p.sliding ? .8f + .45f * p.curDyn + .25f * p.gust * life * .5f : 1; if (p.sliding && p.hand >= 0) push *= .65f + .9f * p.hand; p.x = std::min(1.f, p.x + dt / p.xT * push); p.glide = std::min(1.f, p.glide + dt / p.glideT * push); }
        { float vt = p.sliding && p.glide < 1 ? std::sin(PI * clampf(p.glide, 0, 1)) : 0; vt = std::sqrt(vt) * clampf(.45f + .08f * std::fabs(p.leapN), 0, 1); p.veil += (vt - p.veil) * (1 - std::exp(-dt / .03f)); if (p.sliding && p.glide >= .999f && p.hand < 0 && p.veil < .01f) p.sliding = false; } p.dip *= std::exp(-dt / (.024f * low));
        float want = blow(p.ch, p.vel); if (mpe && p.ch > 1 && p.sliding) p.hand = press[p.ch]; if (std::fabs(want - p.curDyn) > .015f) { p.curDyn += clampf(want - p.curDyn, -.04f, .04f); Sheet o; sheet(p.in, (float)p.key, p.curDyn, o); std::memcpy(p.to.lv, o.lv, sizeof o.lv); std::memcpy(p.to.air, o.air, sizeof o.air); }
        /* loudness of this moment in dB around the note */
        float body = (reed ? 1.35f : 1.7f) * sv * vb + life * (.55f * p.slow + .10f * p.mid) - 5.f * p.dip * (p.x < 1 ? 1 : .4f) - 1.2f * (1 - std::exp(-p.t / .5f)) * .5f;
        float base = -20 + 19 * p.curDyn, m = smooth(p.x), e = p.env; float nyq = std::min(15000.f, sr * .42f);
        const float hzNow = p.fFrom * std::pow(p.f / p.fFrom, way(p));
        for (int k = 0; k < K; ++k) {
            p.w1[k] += p.r.bi() * .19f - p.w1[k] * dt * 9; p.w2[k] += p.r.bi() * .42f - p.w2[k] * dt * 55;     /* two walks of its own */
            float wide = k == 0 ? .12f : std::min(1.f, .30f + .11f * k), vk = std::sin(TAU * (p.vph + p.lag[k]));
            float lv = p.from.lv[k] + (p.to.lv[k] - p.from.lv[k]) * m + p.pk[k] + base + body * p.slope[k] + (vk - vb) * .5f * sv * p.slope[k] * (k ? 1 : 0) + life * wide * (2.7f * p.w1[k] + 2.3f * p.w2[k]) - 1.6f * s.warm * std::log2(1.f + k) * .5f - p.veil * (reed ? .55f : 1.f) * ((k == 0 ? 1.f : 2.2f + 3.2f * std::log2((float)k + 1)) + 1.6f * p.w2[k]);
            /* the tone builds from the bottom: the more breath, the more overtones have joined */
            float ek = std::pow(std::max(e, 1e-5f), 1 + (reed ? .10f : .16f) * k); if (!reed && k == 1) ek += (.35f + .55f * p.vel) * p.husk * std::exp(-std::max(0.f, p.t - p.pre) / (.038f * low)) * e;
            float g = std::pow(10.f, lv / 20) * ek, hz = hzNow * (k + 1); g *= clampf((nyq - hz) / 2500, 0, 1);
            p.da[k] = (g - p.a[k]) / CB; }
        /* pitch: in tune, alive */
        float cents = life * (2.2f * p.jit + 2.4f * p.slow + .8f * clampf(p.jit2, -2, 2)) + 26.f * sv * vb - (reed ? 14 : 22) * std::exp(-std::max(0.f, p.t - p.pre) / (.026f * low)) * (1.2f - .6f * p.vel) - 9 * p.dip * .5f + (p.gate ? 0 : -9 * (1 - e)) + p.veil * life * (5.f * p.jit + 6.f * p.w1[1]);
        p.inc = hzNow * std::exp2(cents / 1200 + bent(p.ch) / 12) / sr;
        /* THE AIR. It is there before the tone. Low notes: lips wide, slow broad air, much of it misses the edge. High notes:
           a small opening, thin fast air, brighter and less of it. It never stands still: gusts, a slow drift per colour,
           it swells with the vibrato and it runs out towards the end of a long breath */
        p.press += ((p.gate ? 1.f : 0.f) - p.press) * (1 - std::exp(-dt / (p.gate ? (p.att == 2 ? .030f : .010f) : .06f))); const float ts = std::max(0.f, p.t - p.pre); p.chiff *= std::exp(-dt / ((p.att == 0 ? .022f : p.att == 1 ? .035f : .060f) * std::sqrt(low)));
        p.lungs = std::max(0.f, p.lungs - dt * (.075f + .07f * p.curDyn) * (reed ? .45f : 1.f + .5f * (1 - H))); const float tired = clampf((.42f - p.lungs) / .42f, 0, 1);
        if (p.r.bi() > 1 - 2 * dt * 3.2f) p.gustTo = p.r.bi() * (p.r.bi() > .55f ? 1.7f : .8f); p.gust += (p.gustTo - p.gust) * (1 - std::exp(-dt / .085f)); p.leapUp *= std::exp(-dt / (.055f * std::sqrt(low)));
        for (int b = 0; b < 6; ++b) {
            p.aw[b] += p.r.bi() * .17f - p.aw[b] * dt * 7; p.af[b] += p.r.bi() * .40f - p.af[b] * dt * 60;
            const float col = (b - 2.f), wide = reed ? 0 : (1 - H) * (1 - H);
            float lv = p.from.air[b] + (p.to.air[b] - p.from.air[b]) * m + base + 18 * (s.air - .5f) + (reed ? 0 : 0) + (b == 5 ? -3 * s.warm : 0);
            lv += reed ? 0 : 6.5f * wide - 2.f * col * wide + 1.6f * col * clampf(H - .45f, 0, 1) * 2 - 2.5f * clampf(1 - std::fabs(H - .45f) * 3, 0, 1);    /* the register */
            lv += 1.5f * std::min(3.f, std::max(-4.f, body)) + life * (1.5f * p.gust * (b > 0) + 1.7f * p.aw[b] + 2.2f * p.af[b]);                                          /* never still */
            lv += p.veil * (reed ? 5.f : 6.5f) * (b > 0 && b < 5 ? 1 : .4f) + tired * (2.5f + 1.2f * col) + p.leapUp * (p.leapUp > 0 ? 2.5f + 1.8f * col : 1.6f * col - 1.f) * (reed ? .3f : 1);                                         /* the last of the breath; a leap */
            static const float TC[3][6] = {{0, .2f, .7f, 1, 1, .5f}, {.2f, .6f, 1, .9f, .5f, .2f}, {.4f, .9f, 1, .6f, .3f, .1f}};
            float hit = (reed ? 9.f : 11.f) * p.chiff * TC[p.att][b] * (.45f + .7f * p.vel) + 4.5f * p.dip * (reed ? .4f : 1);
            float open = speaks ? .45f + .55f * std::max(e, p.chiff) : .30f + .25f * p.chiff; p.ag[b] += (std::pow(10.f, std::min(lv + hit, base - 9) / 20) * p.press * open - p.ag[b]) * .4f; }
        /* a long phrase is over: the player takes a breath */
        if (!p.gate && p.inhT < 0 && p.lungs < .72f && p.tRel > .07f && s.inhale > .01f) p.inhT = 0;
        if (p.inhT >= 0) { p.inhT += dt; const float T = .20f + .20f * (1 - p.lungs), u = p.inhT / T; float g = u < 1 ? std::sin(PI * std::pow(u, 1.35f)) : 0; g *= g; float w = .012f * s.inhale * (1.3f - p.lungs) * (1 + .25f * p.af[2]);
            const float IC[6] = {.1f, .5f, 1.f, 1.15f, .45f, .12f}; for (int b = 0; b < 6; ++b) p.ag[b] = std::max(p.ag[b] * .9f, 0.f); p.inh = g * w; for (int b = 0; b < 6; ++b) p.aw[b] = p.aw[b]; for (int b = 0; b < 6; ++b) p.ag[b] += (p.inh * IC[b] - p.ag[b]) * .5f; if (u >= 1.1f) { p.inhT = 99; } }
        p.pulse = clampf(.06f + .34f * p.curDyn * (1 - H), 0, .4f) * e;   /* only low, loud notes chop their air audibly */
        const bool drawing = p.inhT >= 0 && p.inhT < 50;
        if (!p.gate && !drawing && p.tRel > .15f && e < 1e-4f && p.press < 1e-3f) p.on = false;
        (void)ts;
    }
    float tick(Solo &p) {
        if (++p.tick >= CB) { p.tick = 0; step(p); if (!p.on) return 0; }
        p.ph += p.inc; if (p.ph >= 1) p.ph -= 1; float w = TAU * (float)p.ph, c1 = std::cos(w), s1 = std::sin(w), c = c1, sn = s1, o = 0;
        for (int k = 0; k < K; ++k) { p.a[k] += p.da[k]; o += p.a[k] * (c * p.c0[k] - sn * p.s0[k]); float cn = c * c1 - sn * s1; sn = sn * c1 + c * s1; c = cn; }
        /* turbulence: rides on the wave, rings in the tube (peaks near the overtones, never a flat hiss) */
        float n = p.r.bi(), q = 0; for (int b = 0; b < 6; ++b) q += p.bd[b].run(n) * p.ag[b] * (float)(b < 2 ? 3.2f - b : 1.6f - .2f * b) * 1.3f * AIRN[b];
        /* no hiss on top: the deep ones are dull tubes */
        { const float w0 = p.in == BASS_NEY ? .42f : p.in == LOW_NEY ? .50f : .56f; p.bz += w0 * (q - p.bz); p.breathIn += w0 * (p.bz - p.breathIn); q = p.breathIn; }
        q *= 1 + p.pulse * c1; float back = p.tube.read(std::max(2.f, (float)p.pipe / std::max(p.inc, 1e-5f) - 1)); p.tl += .5f * (back - p.tl); float in = q + .80f * p.tl; p.tube.push(in); q = (.42f * q + .46f * in) * (p.pipe == 1 ? 2.3f : p.pipe == 2 ? 2.6f : 2.1f);   /* a ney is half breath */
        /* pads closing */
        p.thump *= .9988f; p.thv += (p.thump * n * .02f - p.thz * .0011f - p.thv * .02f); p.thz += p.thv; 
        return o * 1.414f + q + p.thz * .02f * p.vel; }
    static constexpr float AIRN[6] = {2.6f, 1.7f, 1.3f, 2.4f, 2.6f, .55f};
    void render(float *L, float *R, int n) {
        /* nothing sounds and the room is empty: nothing to compute */
        bool any = false; for (auto &p : v) any |= p.on; if (any) still = 0; else if (still > (int)(sr * .4f)) { if (!clean) { rev.clear(); for (auto &h : hall) { std::fill(h.d.b.begin(), h.d.b.end(), 0.f); h.z[0] = h.z[1] = 0; } std::fill(la[0].begin(), la[0].end(), 0.f); std::fill(la[1].begin(), la[1].end(), 0.f); clean = true; } std::fill(L, L + n, 0.f); std::fill(R, R + n, 0.f); return; }
        clean = false;
        rev.set(sr, s.size, .25f, .5f, .34f); const float dry = std::cos(s.room * PI / 2), wet = std::sin(s.room * PI / 2);
        for (int i = 0; i < n; ++i) { float l = 0, r = 0, g[3]{};
            for (int j = 0; j < N; ++j) if (v[j].on) { float x = tick(v[j]); if (!std::isfinite(x)) { v[j].on = false; x = 0; } l += x * std::sqrt(.5f * (1 - v[j].pan)); r += x * std::sqrt(.5f * (1 + v[j].pan)); g[j % 3] += x; }
            float el = 0, er = 0; for (int h = 0; h < 3; ++h) { float a, b; hall[h].run(g[h], a, b); if (h & 1) std::swap(a, b); el += a; er += b; }
            l += el * (.4f + s.room); r += er * (.4f + s.room); float wl, wr; rev.run(l, r, wl, wr, 1); l = (l * dry + wl * wet) * s.volume; r = (r * dry + wr * wet) * s.volume;
            float pk = std::max(std::fabs(l), std::fabs(r)), need = pk > .7f ? .7f / pk : 1; lt = need < lt ? need : lt + (1 - lt) * .00008f; lg += (lt - lg) * .035f; float ol = la[0][lp], orr = la[1][lp]; la[0][lp] = l; la[1][lp] = r; if (++lp >= (int)la[0].size()) lp = 0; L[i] = ol * lg; R[i] = orr * lg; if (std::fabs(L[i]) + std::fabs(R[i]) > 2e-6f) still = 0; else ++still; } }
};
}
}
