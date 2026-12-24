/* SPDX-License-Identifier: MPL-2.0
 * WUESTENWIND - the ney player, third engine. Recorded tones of a real ney (res/tones.raw), moved by a player who only knows what a
 * keyboard tells him: key down, key up, the wheel. The model is tools/recorded/breath.py.
 * - one breath = one line of pitch and strength; every recording enters in step with the wave that already sounds
 * - from tone to tone like a finger on a hole: 20 to 30 ms, the body of the tone gives way meanwhile
 * - Soul: a held tone tries to break out, tips over into the octave, brushes a neighbour; let go, it falls into the next tone, or just stops
 * - the air is made here, warm and behind the tone, and rubs on the raw cane (WOOD)
 * - every pitch is free (quarter tones), see maqam.h */
#pragma once
#include "room.h"
#include <memory>
namespace ww
{
namespace alive
{
using namespace pk;
#include "tones.inc"
enum { NEY, LOW_NEY, BASS_NEY, NA };
static const char *const NAME[NA] = {"NEY", "LOW NEY", "BASS NEY"};
static const int BOTTOM[NA] = {57, 52, 45};
static const float SHIFT[NA] = {0, 5, 12};      /* a longer tube is the same tube, played slower */
constexpr int CT = 32;
inline float smo(float x) { x = clampf(x, 0, 1); return x * x * (3 - 2 * x); }
inline float dB(float x) { return std::exp(x * .11512925f); }
/* what all players share: the recordings, and the breath as five endless noises (48 kHz) */
struct Bank {
    static constexpr int LOOP = 1 << 17; enum { M1, M2, M3, TOP, PORE, NL }; const int16_t *pcm = nullptr; std::vector<float> loop[NL];
    static float norm(Rng &r) { float s = 0; for (int i = 0; i < 6; ++i) s += r.bi(); return s * .70710678f; }
    void fir(int which, const std::vector<float> &h, Rng &r, bool unit) {
        std::vector<float> x((size_t)LOOP + h.size()); for (int i = 0; i < LOOP; ++i) x[(size_t)i] = norm(r); for (size_t i = 0; i < h.size(); ++i) x[(size_t)LOOP + i] = x[i]; auto &y = loop[which]; y.assign((size_t)LOOP, 0.f); double p = 0; const int m = (int)h.size();
        for (int i = 0; i < LOOP; ++i) { float s = 0; const float *a = x.data() + i, *b = h.data(); for (int k = 0; k < m; ++k) s += a[k] * b[k]; y[(size_t)i] = s; p += (double)s * s; }
        if (unit) { const float g = (float)(1 / std::sqrt(p / LOOP)); for (float &v : y) v *= g; } }
    static std::vector<float> band(int n, float lo, float hi) { std::vector<float> h((size_t)n); for (int i = 0; i < n; ++i) { const float t = (float)i - (float)(n - 1) / 2, w = .54f - .46f * std::cos(TAU * (float)i / (float)(n - 1)); auto s = [&](float f) { const float c = 2 * f / 48000; return std::fabs(t) < 1e-4f ? c : std::sin(PI * c * t) / (PI * t); }; h[(size_t)i] = (s(hi) - s(lo)) * w; } return h; }
    void make(const int16_t *x) {
        if (pcm) return; Rng r; r.s = 0x2ab9c1u; fir(M1, band(141, 230, 560), r, true); fir(M2, band(141, 430, 1000), r, true); fir(M3, band(141, 780, 1700), r, true); fir(PORE, band(121, 180, 1300), r, true);
        static const float F[10] = {45, 90, 180, 350, 700, 1400, 2800, 5600, 11200, 20000}, L[10] = {-90, -80, -70, -56, -42, -34, -37, -52, -72, -99}; constexpr int M = 256; std::vector<float> h((size_t)M); float H[M / 2 + 1];
        for (int k = 0; k <= M / 2; ++k) { const float f = clampf(24000.f * (float)k / (M / 2), 45, 20000); int i = 0; while (i < 8 && F[i + 1] < f) ++i; const float u = std::log2(f / F[i]) / std::log2(F[i + 1] / F[i]); auto per = [&](int j) { return L[j] - 10 * std::log10(F[j] * .707f / 24000); }; H[k] = dB(per(i) + (per(i + 1) - per(i)) * u); }
        for (int n = 0; n < M; ++n) { float s = H[0] + H[M / 2] * ((n - M / 2) & 1 ? -1.f : 1.f); for (int k = 1; k < M / 2; ++k) s += 2 * H[k] * std::cos(TAU * (float)k * (float)(n - M / 2) / M); h[(size_t)n] = s / M * (.5f - .5f * std::cos(TAU * (float)n / M)); }
        fir(TOP, h, r, false); pcm = x; }
};
/* wanders smoothly around 0, spread about 1, hz new places a second */
struct Drift { float a = 0, b = 0, u = 1; float step(Rng &r, float hz, float dt) { u += hz * dt; if (u >= 1) { u -= std::floor(u); a = b; b = Bank::norm(r) * 1.1f; } return a + (b - a) * smo(u); } };
struct Knobs { int inst = NEY; float air = .5f, vib = .5f, vibHz = 4.6f, life = .5f, room = 0, size = .5f, volume = .8f, slide = 0, warm = .5f, wood = .5f; bool mono = true; };
struct Head { const Rec *n = nullptr; double pos = 0; float per = 100, in = 1, inStep = 0, out = 1, outStep = 0; bool on = false; };
struct Voice {
    static constexpr int H = 5; bool on = false, gate = false; int in = 0, key = 60, ch = 1; uint32_t age = 0; Rng r;
    float vel = .7f, dyn = .7f, env = 0, f = 262, pan = 0;                                        /* env, dyn, f: for the picture and the scale's stones */
    Head h[H]; int cur = 0, lastRec = -1, lastRec2 = -1, tick = 0;
    /* the line of pitch */
    float K = 60, from = 60, mid = 60, to = 60, tK = 9, wK = .03f, gK = 0, cK = 0, land = 0; bool two = false;
    float t = 0, tn = 0, tr = 0, pace = 1, up = 1.2f, vOn = 1, vph = 0, dip = 0, dipW = .018f, arch = 0;
    /* what he does without being asked */
    int bKind = 3, bLast = -1, eKind = 0, eLast = -1, xKind = 3, xLast = -1; float enS = 0, holeS = 0, fS = 0, carry = 0, own = 0, openS = 0, vS = 0, bA = 0, bT = .05f, eAt = 9, eA = 0, eT = .1f, eP = 1, eWait = 0, xA = 0, xT = .1f, xD = 0, xB = 0, crackT = 0, crack = 0, crackTo = 0, crackLen = 0;
    /* the breath */
    struct Push { float t = 99, a = 0, up = .2f, hold = .1f, down = .5f; } push[3]; int pushAt = 0; float leanAt = 9, leanG = 0, leanW = .4f, exhale = 0; Drift w1, w2, w3, w4, m1[3], m2[3], d1, d2, d3; uint32_t nAt[Bank::NL]{}; float nFrac = 0;
    float rms = 1, lp1 = 0, lp2 = 0, s1 = 0, s2 = 0, s3 = 0, b1 = 0, b2 = 0;
    struct Ctl { float amp = 0, g1 = 1, g2 = 1, g3 = 1, crack = 0, speed = 1, air = 0, rough = 0, m[3]{}, top = 0; } c, d;
    float u() { return .5f + .5f * r.bi(); } float un(float a, float b) { return a + (b - a) * u(); }
    int pick(const float *p, int n, int last, int plain) { float q[6], s = 0; for (int i = 0; i < n; ++i) s += q[i] = std::max(0.f, p[i]) * (i == last && i != plain ? .25f : 1.f); float x = u() * s; for (int i = 0; i < n; ++i) if ((x -= q[i]) <= 0) return i; return n - 1; }
};
struct Players {
    static constexpr int N = 10; Voice v[N]; Knobs s; const Bank *bank = nullptr; Reverb rev; Biquad body[2][3]; float sr = 48000, expr = 1, wheel = 0; uint32_t clock = 0; float press[17]{}, bend[17]{}, pushKey = 0, bendAll = 0; bool mpe = true; int still = 0; bool clean = false, raw = false; float woodNow = -1, hz1[2]{}, hz2[2]{};
    std::vector<float> la[2]; int lp = 0; float lg = 1, lt = 1; float recent[8]{}; int nRecent = 0;
    /* the tones a finger may brush: those of the scale (cents from C, sorted within the octave), or without a scale those that were just played */
    float steps[8]{}; int nSteps = 0;
    void prepare(float x, const Bank *b) { sr = x; bank = b; for (int i = 0; i < N; ++i) v[i].r.s = 0x1f3du * (uint32_t)(i * 31 + 7); rev.init(x); la[0].assign((size_t)(x * .002f), 0); la[1] = la[0]; woodNow = -1; }
    float blow(int ch, float vel) const { const float w = clampf(vel * expr, 0, 1), q = std::max(pushKey, mpe && ch > 1 ? press[ch] : 0.f); return std::min(1.05f, w + (1.05f - w) * q * .85f); }
    float bent(int ch) const { return bendAll + (mpe && ch > 1 ? bend[ch] : 0.f); }
    void allOff() { for (auto &p : v) if (p.on && p.gate) letGo(p, false); }
    float near(float k, bool up) const {
        float best = 99; auto see = [&](float pc) { float d = std::fmod((up ? pc - k : k - pc) + 1200.f, 12.f); if (d < .45f) d += 12; best = std::min(best, d); };
        if (nSteps) { for (int i = 0; i < nSteps; ++i) see(steps[i]); } else { for (int i = 0; i < std::min(nRecent, 8); ++i) see(recent[i]); if (best > 3.1f) best = 2; }
        return up ? std::min(best, 3.f) : -std::min(best, 3.f); }
    const Rec *choose(Voice &p, float at, bool deep, const Rec **second) {      /* a recording near this height, not one of the last two; above its range the same tone at its first speed, an octave up */
        const Rec *b = nullptr, *b2 = nullptr; float c1 = 1e9f, c2 = 1e9f; (void)deep;
        for (int i = 0; i < NRECS; ++i) for (int o = 0; o < 2; ++o) { const float c = std::fabs((float)(RECS[i].k + 12 * o) - at) * 3 + (o ? .8f : 0) + (i == p.lastRec || i == p.lastRec2 ? 2.4f : 0.f) + (RECS[i].len < 60000 ? .9f : 0.f) + .5f * p.u(); if (c < c1) { if (b != &RECS[i]) b2 = b, c2 = c1; b = &RECS[i]; c1 = c; } else if (c < c2 && b != &RECS[i]) b2 = &RECS[i], c2 = c; }
        if (second) *second = b2; return b; }
    float read(const Rec *n, double pos) const { const int i = (int)pos; if (i < 1 || i + 2 >= n->len) return 0; const int16_t *x = bank->pcm + n->start; const float q = (float)(pos - i), a = x[i - 1], b = x[i], e = x[i + 1], g = x[i + 2]; return (b + .5f * q * (e - a + q * (2 * a - 5 * b + 4 * e - g + q * (3 * (b - e) + g - a)))) * (8 / 32767.f); }
    float wave(const Rec *n, double pos) const { const int i = (int)pos; if (i < 0 || i + 1 >= n->len) return 0; const int16_t *x = bank->pcm + n->start; const float q = (float)(pos - i); return ((float)x[i] + q * (float)(x[i + 1] - x[i])) * (8 / 32767.f); }
    static float period(const Rec *n) { return 48000.f / mtof((float)n->k); }
    /* the place where the new recording's wave is in step with the one that sounds */
    double inStep(const Voice &p, const Rec *n, double start, float *how) const {
        const Head *o = nullptr; for (auto &q : p.h) if (q.on && (!o || q.in * q.out > o->in * o->out)) o = &q; if (!o) { if (how) *how = 1; return start; }
        constexpr int M = 160; const double per = period(n), hop = per * 4 / M, hopO = hop * std::exp2((n->k - o->n->k) / 12.); float ref[M], re = 1e-9f; for (int i = 0; i < M; ++i) { ref[i] = wave(o->n, o->pos + i * hopO); re += ref[i] * ref[i]; }
        float best = -9; double at = start; for (int c = 0; c < 48; ++c) { float z = 0, e = 1e-9f; const double s0 = start + per * c / 48; for (int i = 0; i < M; ++i) { const float a = wave(n, s0 + i * hop); z += a * ref[i]; e += a * a; } z /= std::sqrt(e * re); if (z > best) { best = z; at = s0; } }
        if (how) *how = best; return at; }
    void head(Voice &p, const Rec *n, double pos, float fade) {
        for (auto &q : p.h) if (q.on && q.outStep == 0) q.outStep = 1 / fade; int i = -1; for (int k = 0; k < Voice::H; ++k) if (!p.h[k].on) i = k; if (i < 0) { i = 0; for (int k = 1; k < Voice::H; ++k) if (p.h[k].out < p.h[i].out) i = k; }
        Head &q = p.h[i]; q = Head(); q.on = true; q.n = n; q.pos = pos; q.per = period(n); if (fade > 1) { q.in = 0; q.inStep = 1 / fade; } p.cur = i; }
    float wild() const { return clampf(.75f * s.life + wheel, 0, 1.15f); }
    float much() const { return std::min(1.f, 2 * s.life) * (s.mono ? 1.f : .6f); }
    void begin(Voice &p, bool bound) {
        const float W = wild(); const float a[4] = {.42f, .12f, .05f + .20f * W, .50f - .25f * W}, b[4] = {.22f + .1f * W, .10f, .05f + .22f * W, .62f - .3f * W}; p.bKind = p.bLast = p.pick(bound ? b : a, 4, p.bLast, 3);
        if (p.bKind == 0) { p.bA = -p.un(.35f, .85f) * (1 + .7f * W) * (bound ? .6f : 1.f); p.bT = p.un(.030f, .095f) * (1 + .4f * W); } else if (p.bKind == 1) { p.bA = p.un(.25f, .55f) * (1 + .5f * W); p.bT = p.un(.03f, .06f); } else if (p.bKind == 2) { p.bA = near(p.to, true); p.bT = p.un(.045f, .075f); } else { p.bA = -p.un(.05f, .18f); p.bT = .05f; }
        p.eAt = p.un(.30f, .95f) * (1 - .35f * std::min(1.f, W)) + (p.u() < .30f * (1 - std::min(1.f, W)) * (1 - std::min(1.f, W)) ? p.un(1.2f, 2.4f) : 0.f); p.eKind = -1; p.eLast = -1; p.vOn = p.un(.8f, 1.3f) * (1 - .5f * wheel); p.up = p.un(.9f, 1.6f); p.leanAt = p.un(1.1f, 1.9f);
        p.crackLen = 0; if (p.u() < much() * (.05f + .30f * W) * p.vel * p.vel * (bound ? .4f : 1.f)) { p.crackTo = p.un(.45f, .95f); p.crackLen = p.un(.030f, .075f); p.crackT = 0; }      /* a hard tongue: the tone jumps to its octave first */
        auto &q = p.push[p.pushAt = (p.pushAt + 1) % 3]; q.t = 0; q.a = !bound ? p.un(3.5f, 6.5f) : p.u() < .6f ? p.un(0, 1.5f) : p.un(1.5f, 3.5f); q.up = p.un(.16f, .28f); q.hold = p.un(.05f, .20f); q.down = p.un(.28f, .75f); }
    /* the tone tries to break out */
    void event(Voice &p) {
        const float W = wild(), q[5] = {.40f, .24f, .07f + .28f * W, .18f, .03f + .24f * W}; p.eKind = p.eLast = p.pick(q, 5, p.eLast, -1); p.eT = 0;
        switch (p.eKind) { case 0: case 1: p.eT = p.un(.050f, .150f); p.eA = p.un(.20f, .48f) * (1 + 1.6f * W) * (p.eKind ? -1.f : 1.f); p.eP = p.un(.7f, 1.35f); break; case 2: p.eT = p.un(.040f, .070f); p.eA = near(p.to, p.u() < .75f); break; case 3: p.eT = p.un(.22f, .48f); p.eA = -p.un(.18f, .36f) * (1 + .6f * W); break;
            default: p.eT = p.un(.05f, .13f); p.eA = p.un(-.25f, .35f); p.crackT = 0; p.crackLen = p.eT; p.crackTo = p.un(.35f, .5f + .5f * std::min(1.f, W)) * much(); }
        p.eWait = p.eT + p.un(.30f, 1.9f) * (1 - .74f * std::min(1.f, W)) + (p.u() < .22f + .2f * W ? p.un(.05f, .16f) : .18f); }
    void letGo(Voice &p, bool alive) {
        const float W = wild(), q[4] = {.34f + .12f * W, .17f + .06f * W, .09f + .10f * W, .40f - .32f * W}; p.gate = false; p.tr = 0; p.xKind = alive ? p.pick(q, 4, p.xLast, 3) : 3; if (alive && p.u() > much() * 1.5f) p.xKind = 3; p.xLast = p.xKind; p.xT = p.un(.10f, .20f); p.xD = p.un(0, .035f); p.exhale = p.un(0, 2);
        if (p.xKind == 0) p.xA = near(p.to, false) * p.un(.40f, .95f) * (1 + .40f * W); else if (p.xKind == 1) p.xA = near(p.to, true) * p.un(.40f, .95f) * (1 + .20f * W); else if (p.xKind == 2) { p.xA = near(p.to, true) * p.un(.6f, 1); p.xB = p.un(.5f, 1.2f); p.xT = p.un(.09f, .13f); } else p.xA = -p.un(.08f, .25f);
        if (alive && p.xKind != 3 && p.u() < .25f * W) { p.crackT = 0; p.crackLen = p.un(.04f, .10f); p.crackTo = p.un(.3f, .8f); } }
    void noteOn(int key, float vel, int in = -1, int ch = 1, float cents = 0) {
        if (!bank || !bank->pcm) return; if (in < 0) in = s.inst; ++clock; const float at = (float)key + cents / 100; recent[nRecent < 8 ? nRecent : clock & 7] = std::fmod(at, 12.f); nRecent = std::min(nRecent + 1, 8);
        if (s.mono) for (auto &p : v) if (p.on && p.in == in && (p.gate || p.tr < .03f)) {      /* bound: a finger opens or closes a hole */
            p.gate = true; p.tr = 0; p.ch = ch; p.key = key; p.f = mtof(at); p.vel += (vel - p.vel) * .8f; p.from = line(p); p.carry = p.own; const float leap = at - p.from, far = std::fabs(leap); p.to = at; p.tK = 0; p.wK = p.un(.026f, .040f) + .0012f * far; if (s.slide > .01f) p.wK = std::max(p.wK, (.04f + .42f * s.slide * s.slide + .10f * s.slide) * (.8f + .04f * std::min(12.f, far)) * p.un(.85f, 1.15f)); 
            p.two = far >= 4.5f && s.slide < .15f; p.gK = p.un(.014f, .024f); if (p.two) { p.mid = p.from + (leap > 0 ? 1.f : -1.f) * std::max(1.f, std::floor(far * p.un(.4f, .65f) + .5f)); p.cK = .030f + p.gK; } else p.cK = p.wK * .5f;
            p.land = (.09f * Bank::norm(p.r) - (leap > 0 ? .03f : -.03f)) * much(); p.dip = (p.u() < .5f ? p.un(.8f, 2.4f) : p.un(2, 4.5f)) + .12f * std::min(8.f, far); p.dipW = p.un(.014f, .022f); p.tn = 0; begin(p, true);
            const float fade = 2 * p.un(.020f, .032f) * sr; const Rec *n2 = nullptr, *n = choose(p, at + SHIFT[in], true, &n2); float h1 = 0, h2 = -9; double p1 = inStep(p, n, 300 + p.u() * .25f * n->len, &h1); if (h1 < .88f && n2) { const double q2 = inStep(p, n2, 300 + p.u() * .25f * n2->len, &h2); if (h2 > h1 + .03f) { n = n2; p1 = q2; } } p.lastRec2 = p.lastRec; p.lastRec = (int)(n - RECS); head(p, n, p1, fade); return; }
        Voice *p = nullptr; for (auto &q : v) if (!q.on) { p = &q; break; } if (!p) { p = &v[0]; for (auto &q : v) if ((q.gate ? 1e9f : 0) + (float)q.age < (p->gate ? 1e9f : 0) + (float)p->age) p = &q; }
        const Rng r = p->r; const int l1 = p->lastRec, l2 = p->lastRec2, bl = p->bLast, xl = p->xLast; *p = Voice(); p->r = r; p->lastRec = l1; p->lastRec2 = l2; p->bLast = bl; p->xLast = xl;
        p->on = p->gate = true; p->in = in; p->key = key; p->ch = ch; p->age = clock; p->vel = vel; p->dyn = blow(ch, vel); p->f = mtof(at); p->from = p->to = p->K = at; p->pace = 2.1f - 1.45f * clampf(vel, 0, 1); p->pan = s.mono ? 0 : (float)((clock * 3) % 7) / 6 * 1.1f - .55f; p->vph = p->u(); for (auto &x : p->nAt) x = (uint32_t)(p->u() * (Bank::LOOP - 1)); p->arch = p->dyn - .05f; p->leanG = 0;
        const Rec *n = choose(*p, at + SHIFT[in], false, nullptr); p->lastRec2 = p->lastRec; p->lastRec = (int)(n - RECS); head(*p, n, 300 + p->u() * .25f * n->len, 1); begin(*p, false); control(*p, true); }
    void noteOff(int key, int in = -1) { for (auto &p : v) if (p.on && p.gate && p.key == key && (in < 0 || p.in == in)) letGo(p, true); }
    float line(const Voice &p) const { if (p.tK > 2) return p.to; return p.two ? p.from + (p.mid - p.from) * smo(p.tK / .024f) + (p.to - p.mid) * smo((p.tK - .024f - p.gK) / (.020f + .3f * p.wK)) : p.from + (p.to - p.from) * smo(p.tK / p.wK); }
    static float bell(float x) { return std::exp(-x * x); }
    void control(Voice &p, bool first) {      /* the player, 1500 times a second */
        const float dt = first ? 0 : CT / sr, M = much(), W1 = std::min(1.f, wheel), life = 2 * s.life; Rng &r = p.r; p.t += dt; p.tn += dt; p.tK += dt; if (!p.gate) p.tr += dt; p.crackT += dt;
        const float w1 = p.w1.step(r, 5.9f, dt), w2 = p.w2.step(r, 18, dt); p.dyn += (blow(p.ch, p.vel) - p.dyn) * (first ? 1 : 1 - std::exp(-dt / .035f)); { const float to = p.dyn - .05f + .14f * smo(p.tn / p.up) - .10f * smo((p.tn - p.up) / 3.5f); p.arch += (to - p.arch) * (first ? 1 : 1 - std::exp(-dt / .022f)); }
        p.openS += (smo((p.tn - .35f) / p.up) * (1 - .5f * smo((p.tn - p.up - .4f) / 3)) * (.35f + .9f * p.vel) - p.openS) * (first ? 1 : 1 - std::exp(-dt / .03f)); const float open = p.openS;
        /* pitch */
        const float base = line(p); float K = base, Fd = 0; if (p.tK < 1) { const float q = std::max(0.f, p.tK - .9f * p.wK); K += p.land * std::exp(-q / .045f) * smo(q / .02f); }
        const float q = p.tn; float b = 0; if (q < 1) { if (p.bKind < 2) b = p.bA * std::exp(-std::pow(q / p.bT, 1.4f)); else if (p.bKind == 2) b = p.bA * (1 - smo((q - p.bT) / .018f)); else b = p.bA * std::exp(-q / p.bT); if (p.age != clock || p.tK < 1) if (p.tK < 1 && p.t > p.tn + .001f && p.bKind != 2) b *= smo(q / .016f); } K += M * b;
        if (p.gate && q >= p.eAt) { if (p.eKind < 0) event(p); const float z = q - p.eAt; float e = 0; switch (p.eKind) { case 0: case 1: { const float x = std::sin(PI * std::pow(clampf(z / p.eT, 0, 1), p.eP)); e = p.eA * x * x; break; } case 2: e = p.eA * smo(z / .016f) * (1 - smo((z - p.eT) / .018f)); Fd -= 2.5f * (bell((z - .008f) / .014f) + bell((z - p.eT - .009f) / .014f)); break; case 3: { const float x = std::sin(PI * clampf(z / p.eT, 0, 1)); e = p.eA * x * x; break; } default: e = p.eA * std::sin(PI * clampf(z / p.eT, 0, 1)); } p.eWait -= 0; K += M * e; if (z >= p.eWait) { p.eAt = q; p.eKind = -1; } }
        float en = 0; if (!p.gate) { const float x = p.tr; float e = 0; switch (p.xKind) { case 0: e = p.xA * smo((x - p.xD) / p.xT); break; case 1: e = p.xA * smo((x - p.xD) / (.8f * p.xT)); break; case 2: { const float y = std::sin(PI * clampf(x / p.xT, 0, 1)); e = p.xA * y * y - p.xB * smo((x - .11f) / .16f); break; } default: e = p.xA * smo(x / .2f); } K += M * e; en = -(p.xKind != 3 ? 10.f : 20.f) * smo(x / .17f) - 44 * std::pow(clampf((x - .10f) / .32f, 0, 1), 1.3f) - 40 * clampf((x - .42f) / .07f, 0, 1); if (x > .50f) { p.on = false; return; } p.enS = en; } else p.enS *= std::exp(-dt / .008f); en = p.enS;
        p.vph += dt * (s.vibHz + .9f * W1 + .8f * w1); p.vph -= std::floor(p.vph); p.vS += (smo((p.tn - p.vOn) / .9f) - p.vS) * (first ? 1 : 1 - std::exp(-dt / .03f)); const float V = p.vS * 2 * s.vib, vb = V * (std::sin(TAU * p.vph) + .18f * std::sin(2 * TAU * p.vph + .7f)) * (1 + .25f * w1); K += (.11f + .20f * W1) * vb + life * (.050f * w1 + .030f * w2); p.carry *= std::exp(-dt / .010f); p.own = K - base + p.carry; K = base + p.own; p.K = K;
        /* strength */
        float hole = 0; if (p.tK < .2f) { hole = bell((p.tK - p.cK) / p.dipW) * smo(p.tK / .009f); Fd -= (2 + 1.1f * p.dip) * hole; } { const float k = first ? 1 : 1 - std::exp(-dt / .0025f); p.holeS += (p.dip * hole - p.holeS) * k; p.fS += (Fd - p.fS) * k; Fd = p.fS; }
        static const float ON[9] = {-90, -26, -15, -10, -7.5f, -5.5f, -3.5f, -1.8f, 0}, TT[9] = {0, .02f, .04f, .06f, .08f, .10f, .13f, .17f, .24f}; float on = 0; { const float x = p.t / p.pace; if (x < .24f) { int i = 0; while (TT[i + 1] < x) ++i; on = ON[i] + (ON[i + 1] - ON[i]) * (x - TT[i]) / (TT[i + 1] - TT[i]); } }
        const float D = -17 * (1 - clampf(p.arch, 0, 1.05f)) + .55f * vb + life * (.85f * w1 + .55f * w2) - p.holeS + on + en, a = clampf(D + 4, -30, 3), Ot = open + .10f * w1, warm = -(s.warm - .5f); p.env = dB(std::max(-60.f, on + en));
        /* over into the octave: half a wave later the same wave again, the odd overtones cancel out */
        float cr = 0; if (p.crackLen > 0 && p.crackT < p.crackLen + .04f) cr = p.crackTo * smo(p.crackT / .009f) * (1 - smo((p.crackT - p.crackLen) / .022f));
        p.crack += (cr - p.crack) * (first ? 1 : 1 - std::exp(-dt / .004f)); cr = p.crack; Voice::Ctl c; c.crack = cr; c.amp = .30f * dB(D + 1.5f * cr); c.g1 = dB(.25f * a + 1.8f * Ot + Fd + 10 * warm); c.g2 = dB(.22f * a + 1.2f * Ot + 12 * warm); c.g3 = dB(.30f * a + 10 * warm);
        /* breath */
        float ps = -10.5f; for (auto &x : p.push) if (x.t < 6) { x.t += dt; ps += x.a * smo(x.t / x.up) * std::exp(-std::max(0.f, x.t - x.hold) / x.down); } if (p.gate && p.tn > p.leanAt) { if (p.leanG == 0) { p.leanG = p.un(1.5f, 4.2f); p.leanW = p.un(.32f, .70f); } const float x = (p.tn - p.leanAt) / p.leanW - 1.7f; ps += p.leanG * bell(x); if (x > 1.8f) { p.leanAt = p.tn + p.un(.1f, .8f); p.leanG = 0; } }
        ps = clampf(ps + 2.2f * p.w3.step(r, 2.4f, dt) + p.w4.step(r, 6.7f, dt), -17, -3); if (!p.gate) ps += p.exhale * smo(p.tr / .08f) * std::exp(-p.tr / .16f); const float early = std::max(D, -32 - 200 * clampf((p.tr - .40f) / .1f, 0, 1) - 55 * (1 - smo(p.t / .22f)) - 44 * clampf((p.tr - .03f) / .42f, 0, 1)), A = .25f * early + .75f * D + ps + open + .45f * Fd;
        const float damp = std::exp(clampf(.26f * p.d1.step(r, 11, dt) + .22f * p.d2.step(r, 19, dt) + .12f * p.d3.step(r, 34, dt), -.9f, .75f)), airK = s.air <= .001f ? 0 : s.air < .5f ? 4 * s.air * s.air : dB(26 * (s.air - .5f)); float g[3], G = 0; for (int i = 0; i < 3; ++i) { g[i] = std::exp(.75f * p.m1[i].step(r, 1.7f, dt) + .45f * p.m2[i].step(r, 4.5f, dt)); G += g[i] * g[i]; } G = 1.6f * .7943f / std::sqrt(G); static const float LV[3] = {.02818f, .02985f, .02113f};
        c.air = .30f * dB(A); for (int i = 0; i < 3; ++i) c.m[i] = g[i] * G * LV[i] * damp * airK; c.top = dB(.35f * clampf(ps, -14, 2)) * (.75f + .25f * damp) * airK * dB(8 * warm); c.rough = .030f * dB(.9f * clampf(ps + 8, -5, 6)) * (s.wood < .5f ? 4 * s.wood * s.wood : dB(20 * (s.wood - .5f))) * dB(5 * cr);
        /* the recordings under it: longer than one of them means over into another place of it, in step */
        Head &h = p.h[p.cur]; float tremble = 0; if (h.on) { tremble = (float)DEV[h.n->dev + std::min((int)(h.pos / 480), (h.n->len - 1) / 480)] * .005f * .6f; if (h.pos > h.n->len - 6500 * std::exp2((K + bent(p.ch) - h.n->k) / 12) - 200) { const Rec *n = h.n; head(p, n, inStep(p, n, n->len * p.un(.12f, .38f), nullptr), .09f * sr); } }
        c.speed = std::exp2((K + bent(p.ch) + M * tremble) / 12) * 48000 / sr;      /* times 2^(-key of the recording) in the loop */
        if (first) { p.c = c; p.d = Voice::Ctl(); p.c.amp = p.c.air = 0; p.d.amp = c.amp / CT; p.d.air = c.air / CT; p.d.speed = 0; p.d.g1 = p.d.g2 = p.d.g3 = 0; } else { constexpr float k = 1.f / CT; auto &o = p.c; p.d.amp = (c.amp - o.amp) * k; p.d.g1 = (c.g1 - o.g1) * k; p.d.g2 = (c.g2 - o.g2) * k; p.d.g3 = (c.g3 - o.g3) * k; p.d.crack = (c.crack - o.crack) * k; p.d.speed = (c.speed - o.speed) * k; p.d.air = (c.air - o.air) * k; p.d.rough = (c.rough - o.rough) * k; p.d.top = (c.top - o.top) * k; for (int i = 0; i < 3; ++i) p.d.m[i] = (c.m[i] - o.m[i]) * k; } }
    void render(Voice &p, float *out, int n) {
        const float x1 = 1 - std::exp(-TAU * 620 / sr), x2 = 1 - std::exp(-TAU * 1700 / sr), x3 = 1 - std::exp(-TAU * 3200 / sr), xl = 1 - std::exp(-TAU * 900 / sr), xh = 1 - std::exp(-TAU * 250 / sr), xb = 1 - std::exp(-TAU * 2200 / sr), xr = 1 - std::exp(-1 / (.02f * sr)), nr = 48000 / sr; auto &c = p.c; auto &d = p.d;
        for (int i = 0; i < n; ++i) {
            if (++p.tick >= CT) { p.tick = 0; control(p, false); if (!p.on) { for (; i < n; ++i) out[i] = 0; return; } }
            float x = 0; for (auto &h : p.h) if (h.on) { float y = read(h.n, h.pos); if (c.crack > .001f) y += .5f * c.crack * (read(h.n, h.pos + .5 * h.per) - y) + .25f * c.crack * y; const float g = smo(h.in) * (1 - smo(1 - h.out)); x += y * g; h.pos += c.speed * std::exp2(-h.n->k / 12.f); if (h.in < 1) h.in = std::min(1.f, h.in + h.inStep); if (h.outStep > 0) { h.out -= h.outStep; if (h.out <= 0) h.on = false; } if (h.pos > h.n->len - 4) h.on = false; }
            p.s1 += x1 * (x - p.s1); const float r1 = x - p.s1; p.s2 += x2 * (r1 - p.s2); const float r2 = r1 - p.s2; p.s3 += x3 * (r2 - p.s3); const float r3 = r2 - p.s3; const float y = p.s1 + c.g1 * (p.s2 + c.g2 * (p.s3 + c.g3 * r3));
            /* the air swings in and out of the edge with the wave, and rubs on the cane */
            p.lp1 += xl * (x - p.lp1); p.lp2 += xl * (p.lp1 - p.lp2); p.rms += xr * (p.lp2 * p.lp2 - p.rms); const float gate = 1 + .45f * clampf(p.lp2 / (std::sqrt(p.rms) * 1.414f + 1e-4f), -1, 1); p.b1 += xb * (x - p.b1); p.b2 += xh * (p.b1 - p.b2); const float body = p.b1 - p.b2;
            p.nFrac += nr; const uint32_t go = (uint32_t)p.nFrac; p.nFrac -= (float)go; float z[Bank::NL]; for (int k = 0; k < Bank::NL; ++k) { p.nAt[k] = (p.nAt[k] + go) & (Bank::LOOP - 1); const float *q = bank->loop[k].data(); z[k] = q[p.nAt[k]] + p.nFrac * (q[(p.nAt[k] + 1) & (Bank::LOOP - 1)] - q[p.nAt[k]]); }
            out[i] = c.amp * y + c.air * (z[0] * c.m[0] + z[1] * c.m[1] + z[2] * c.m[2] + z[3] * c.top) * gate + c.amp * c.rough * z[4] * body;
            c.amp += d.amp; c.g1 += d.g1; c.g2 += d.g2; c.g3 += d.g3; c.crack += d.crack; c.speed += d.speed; c.air += d.air; c.rough += d.rough; c.top += d.top; for (int k = 0; k < 3; ++k) c.m[k] += d.m[k]; } }
    void render(float *L, float *R, int n) {
        bool any = false; for (auto &p : v) any |= p.on; if (any) still = 0; else if (still > (int)(sr * .4f)) { if (!clean) { rev.clear(); std::fill(la[0].begin(), la[0].end(), 0.f); std::fill(la[1].begin(), la[1].end(), 0.f); clean = true; } std::fill(L, L + n, 0.f); std::fill(R, R + n, 0.f); return; }
        clean = false; if (std::fabs(s.wood - woodNow) > .004f) { woodNow = s.wood; const float q = std::exp2(-SHIFT[s.inst] / 30); for (auto &b : body) { b[0].peak(430 * q, 1.6f, 4 * s.wood, sr); b[1].peak(1180 * q, 2.0f, 9 * s.wood, sr); b[2].peak(2450 * q, 1.7f, 7 * s.wood, sr); } }      /* the cane's own voice */
        rev.set(sr, s.size, .25f, .5f, .30f); const float dry = std::cos(s.room * PI / 2), wet = std::sin(s.room * PI / 2), hc = 1 - std::exp(-TAU * 55 / sr); float o[64];
        for (int at = 0; at < n; at += 64) { const int m = std::min(64, n - at); float l[64]{}, q[64]{};
            for (auto &p : v) if (p.on) { render(p, o, m); const float a = std::sqrt(.5f * (1 - p.pan)), b = std::sqrt(.5f * (1 + p.pan)); for (int i = 0; i < m; ++i) { const float x = std::isfinite(o[i]) ? o[i] : 0; l[i] += a * x; q[i] += b * x; } if (!std::isfinite(o[m - 1])) { const Rng k = p.r; p = Voice(); p.r = k; } }
            for (int i = 0; i < m; ++i) { float x[2] = {l[i], q[i]}; for (int c = 0; c < 2; ++c) { hz1[c] += hc * (x[c] - hz1[c]); x[c] -= hz1[c]; hz2[c] += hc * (x[c] - hz2[c]); x[c] -= hz2[c]; for (auto &b : body[c]) x[c] = b.run(x[c]); }
                if (raw) { L[at + i] = x[0]; R[at + i] = x[1]; continue; }
                float wl = 0, wr = 0; if (wet > .002f) rev.run(x[0], x[1], wl, wr, 1); const float a = (x[0] * dry + wl * wet) * s.volume, b = (x[1] * dry + wr * wet) * s.volume;
                const float pk = std::max(std::fabs(a), std::fabs(b)), need = pk > .7f ? .7f / pk : 1; lt = need < lt ? need : lt + (1 - lt) * .00008f; lg += (lt - lg) * .035f; const float ol = la[0][(size_t)lp], orr = la[1][(size_t)lp]; la[0][(size_t)lp] = a; la[1][(size_t)lp] = b; if (++lp >= (int)la[0].size()) lp = 0; L[at + i] = ol * lg; R[at + i] = orr * lg; if (std::fabs(L[at + i]) + std::fabs(R[at + i]) > 2e-6f) still = 0; else ++still; } } }
};
}
}
