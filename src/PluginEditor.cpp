/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WUESTENWIND) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "WindowSize.h"
#include "UserPresets.h"
#include "TipsText.h"
#include "ManualText.h"
#include "Keys.h"
using namespace ww_ui; using namespace wwp; using juce::Colour;

/* the layout is that of tools/design/scene.py and assets.py */
namespace {
const Colour EMBER(0xffff8a52), INK(0xffffc49c), SILVER(0xffdcd6ce), NIGHT(0xff0a0a0d);      /* one light for everything that shines: carnelian with a fire behind it; what is written is silver */
constexpr int rowK[11] = { REED, WOOD, AIR, WARM, LIFE, SLIDE, VIB, RATE, ROOM, SIZE, VOL };
const juce::Rectangle<int> DISPLAY(1172, 16, 296, 40), PREV(1172, 16, 42, 40), NEXT(1370, 16, 38, 40), SAVE(1406, 16, 60, 40), NAME(1214, 16, 156, 40);
constexpr float RNAME = 107, RGLASS = 88, CELL = 84; constexpr int NTURNS = 24, NSTONES = 21;
using hot::sm;
/* a picture made for the screen's pixels, put exactly on them (while the window is being resized it only stretches) */
void exact(juce::Graphics &g, const juce::Image &im, juce::Point<float> at, float size, float opacity)
{
    const float s = g.getInternalContext().getPhysicalPixelScaleFactor(); g.setOpacity(opacity);
    if (std::abs((float)im.getWidth() - size * s) < 1.0f) g.drawImageTransformed(im, juce::AffineTransform::scale(1.0f / s).translated(at));
    else g.drawImageTransformed(im, juce::AffineTransform::scale(size / (float)im.getWidth()).translated(at));
}
const auto SMOOTH =
#if JUCE_LINUX
    juce::Graphics::lowResamplingQuality;      /* (no graphics card at work there: every pixel is counted) */
#else
    juce::Graphics::mediumResamplingQuality;
#endif
}

Control::Control(Panel &p, int i, int pr) : param(pr), panel(p), index(i), shade(0.94f + 0.10f * (float)((pr * 37 + 11) % 26) / 25.0f) { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setTitle(DEF[pr].name); }
bool Control::hitTest(int x, int y) { return juce::Point<float>((float)x, (float)y).getDistanceFrom({ SIDE * .5f, SIDE * .5f }) < 62.0f; }
/* Every cap is rendered in its own place, with the light it has there, in 24 steps up to the angle where its star looks the same again (FOLD), so that is every place it can have. It turns, the light stands still.
 * The drop of stone has 37 pictures of its own. Between two pictures one melts into the other. What came from use turns along, each knob has its own. The stones of the wreath light up one after the other, as far as the value goes. */
void Control::make(float v)
{
    drawn = v; const int n = madeFor = panel.knobSize; const auto &S = panel.dark, &B = panel.lit, &T = panel.turns; const auto &P = panel.pointer; if (n < 4 || S.w < 4 || B.w < 4 || T.w < 4 || P.w < 4) return;
    constexpr float HALF = SIDE * .5f; const float KX = KNOB_X[index], KY = KNOB_Y[index], u = (float)SIDE / (float)n, sx = (float)S.w / 1500, sy = (float)S.h / 960, tx = (float)T.w / (11 * CELL), ty = (float)T.h / (NTURNS * CELL), px = (float)P.w / (37 * CELL), py = (float)P.h / CELL;
    const float turn = juce::degreesToRadians(v * 270.0f - 135.0f), cs = std::cos(turn), sn = std::sin(turn), period = 360.0f / (float)FOLD[index], step = std::fmod(v * 270.0f - 135.0f + 8 * period, period) / period * (float)NTURNS, way = v * 36; const int t0 = juce::jlimit(0, NTURNS - 1, (int)step), t1 = (t0 + 1) % NTURNS, p0 = juce::jlimit(0, 35, (int)way); const float tf = juce::jlimit(0.0f, 1.0f, step - (float)t0), pf = way - (float)p0;
    const float ra = juce::degreesToRadians(pf * 7.5f), rb = juce::degreesToRadians((pf - 1) * 7.5f), ca = std::cos(ra), sa = std::sin(ra), cb = std::cos(rb), sb = std::sin(rb), ax = AXIS_X[index] - KX, ay = AXIS_Y[index] - KY;
    struct Hair { float x, y, c, s, l, a; } hair[9]; juce::Random r(param * 7919 + 13); for (auto &h : hair) { const float q = 25 * std::sqrt(r.nextFloat()), a = r.nextFloat() * 6.28f, w = r.nextFloat() * 6.28f; h = { q * std::cos(a), q * std::sin(a), std::cos(w), std::sin(w), 4 + 9 * r.nextFloat(), (r.nextInt(3) ? .18f : -.22f) * (.4f + .6f * r.nextFloat()) }; }
    const float w1 = r.nextFloat() * 6.28f, w2 = r.nextFloat() * 6.28f, w3 = r.nextFloat() * 6.28f, age = .08f + .14f * r.nextFloat();
    auto b = pics::blank(n, n);
    auto tap = [](const auto &im, int ch, float x, float y, float *o) { x = juce::jlimit(0.0f, (float)im.w - 1.01f, x); y = juce::jlimit(0.0f, (float)im.h - 1.01f, y); const int i = (int)x, j = (int)y; const float p = x - (float)i, q = y - (float)j; const uint8_t *a = &im.p[(size_t)((j * im.w + i) * ch)], *c = a + im.w * ch; for (int z = 0; z < ch; z++) o[z] = ((float)a[z] * (1 - p) + (float)a[z + ch] * p) * (1 - q) + ((float)c[z] * (1 - p) + (float)c[z + ch] * p) * q; };
    auto stone = [&](float dx, float dy, float *o) {      /* the stone at this place (from the middle of the knob), two pictures of it, each turned the little that is missing */
        dx -= ax; dy -= ay; float a[4], c[4]; auto at = [&](int f, float x, float y, float *z) { tap(P, 4, ((float)f * CELL + juce::jlimit(1.0f, CELL - 1, CELL * .5f + x)) * px - .5f, (CELL * .5f + y) * py - .5f, z); };
        at(p0, dx * ca + dy * sa, dy * ca - dx * sa, a); at(p0 + 1, dx * cb + dy * sb, dy * cb - dx * sb, c); for (int z = 0; z < 4; z++) o[z] = a[z] + (c[z] - a[z]) * pf; };
    {
        const juce::Image::BitmapData bd(b, juce::Image::BitmapData::writeOnly); const float any = sm(0, .02f, v);
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
            const float dx = ((float)x + .5f) * u - HALF, dy = ((float)y + .5f) * u - HALF, d = std::sqrt(dx * dx + dy * dy); if (d > 69.5f) continue;
            float k[3], q0[3], l[3]; const float X = (KX + dx) * sx - .5f, Y = (KY + dy) * sy - .5f; tap(S, 3, X, Y, q0); tap(B, 3, X, Y, l); for (int z = 0; z < 3; z++) k[z] = q0[z];
            if (d < 40) {
                float a[3], c[3]; const float gx = ((float)index * CELL + CELL * .5f + dx) * tx - .5f, gy = CELL * .5f + dy, cap = 1 - sm(39.4f, 41.2f, d); tap(T, 3, gx, ((float)t0 * CELL + gy) * ty - .5f, a); tap(T, 3, gx, ((float)t1 * CELL + gy) * ty - .5f, c);
                const float qx = (dx - ax) * cs + (dy - ay) * sn, qy = (dy - ay) * cs - (dx - ax) * sn, dirt = .5f + .5f * std::sin(qx * .125f + w1 + 1.7f * std::sin(qy * .093f + w2)) * std::sin(qy * .137f + w3), on = 1 - sm(30, 34, d); float m = 1.03f - age * dirt * dirt * 1.6f, worn = 0; for (auto &h : hair) { const float zx = qx - h.x, zy = qy - h.y, w = zx * h.c + zy * h.s, e = zy * h.c - zx * h.s; if (w > 0 && w < h.l) { const float line = std::exp(-e * e * 9) * (1 - w / h.l); m += h.a * line; worn += juce::jmax(0.0f, h.a) * 150 * line; } }
                m = 1 + (shade * m - 1) * on; worn *= on;
                const float tint[3] = { 1, .93f, .84f }; for (int z = 0; z < 3; z++) k[z] += ((a[z] + (c[z] - a[z]) * tf) * m + worn * tint[z] - k[z]) * cap; }
            /* the wreath: 21 stones from the lower left to the lower right, the last one as bright as the value has got into it */
            float most = 0; if (d > 38) { const float at = (std::atan2(dx, -dy) * 57.29578f + 135) / 270 * (NSTONES - 1), q = juce::jlimit(0.0f, (float)(NSTONES - 1), at), j = std::floor(q), f = sm(.32f, .68f, q - j); auto lights = [v](float k) { return juce::jlimit(0.0f, 1.0f, k < .5f ? v * 60 : v * (NSTONES - 1) - k + 1.02f); };
                const float on = (lights(j) * (1 - f) + (j + 1 < NSTONES ? lights(j + 1) : 0.0f) * f) * (1 - sm(.55f, 1.5f, std::abs(at - q))) * sm(38, 43, d) * (1 - sm(60, 69.5f, d)); for (int z = 0; z < 3; z++) { const float e = juce::jmax(0.0f, l[z] - q0[z]) * on; most = juce::jmax(most, e); k[z] += e; } }
            if (d < 42) { float s[4], sh[4]; stone(dx, dy, s); stone(dx - 1.1f, dy - 1.5f, sh); const float over = 1 - s[3] / 255, dk = 1 - .5f * sh[3] / 255; for (int z = 0; z < 3; z++) k[z] = k[z] * dk * over + s[z]; }
            const float A = juce::jmax(1 - sm(61.2f, 63.2f, d), juce::jmin(1.0f, most / 16)); if (A < .004f) continue; const int a8 = juce::roundToInt(255 * A); int o[3]; for (int z = 0; z < 3; z++) o[z] = juce::jlimit(0, a8, juce::roundToInt(k[z] * A)); ((juce::PixelARGB *)bd.getPixelPointer(x, y))->setARGB((uint8_t)a8, (uint8_t)o[0], (uint8_t)o[1], (uint8_t)o[2]); }
    }
    body = pics::finished(b);
}
void Control::paint(juce::Graphics &g)
{
    auto *pr = panel.proc.param(param); const float n = pr->getValue(); if (std::abs(n - drawn) > 1e-5f || madeFor != panel.knobSize) make(n);
    if (body.isValid()) exact(g, body, {}, SIDE, 1);
    if (panel.proc.midiLearn.isLearning(pr->getParameterIndex())) { g.setColour(INK); g.drawEllipse(SIDE * .5f - 64.5f, SIDE * .5f - 64.5f, 129, 129, 2.5f); }
}
void Control::mouseEnter(const juce::MouseEvent &) { panel.show(param); repaint(); }
void Control::mouseExit(const juce::MouseEvent &) { if (!open) panel.show(-1); repaint(); }
void Control::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    if (e.mods.isCommandDown()) return;      /* (typing a value: swtd::ValueEntry) */
    start = p->getValue(); open = true; grip.take(p); panel.show(param);
}
void Control::mouseDrag(const juce::MouseEvent &e)
{
    if (!open) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, start - (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1100.0f : 240.0f));
    if (std::abs(v - p->getValue()) > 1e-6f) p->setValueNotifyingHost(v);
}
void Control::mouseUp(const juce::MouseEvent &) { if (!open) return; open = false; grip.letGo(); if (!isMouseOver()) panel.show(-1); }
void Control::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    auto *p = panel.proc.param(param); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->getDefaultValue()); start = p->getValue();
}
void Control::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, p->getValue() + (float)s * 0.02f); if (std::abs(v - p->getValue()) < 1e-6f) return;
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(v);
}

Bead::Bead(Panel &p, int pr, juce::Rectangle<int> area) : param(pr), panel(p) { setBounds(area); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(shownAs(pr, 1)); }
bool Bead::on() const { return panel.proc.value(param) > .5f; }
void Bead::paint(juce::Graphics &g)
{
    const auto c = juce::Point<float>(15, (float)getHeight() * .5f); if (isMouseOver()) { g.setColour(SILVER.withAlpha(.65f)); g.drawEllipse(c.x - 11.5f, c.y - 11.5f, 23, 23, 1.2f); }
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { g.setColour(INK); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2), 6, 2); }
}
void Bead::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param); if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(on() ? 0.0f : 1.0f); panel.say(juce::String(DEF[param].name) + "   " + shownAs(param, panel.proc.value(param)));
}

/* ---- the ney and the sun. There are two pictures: everything dark, and everything alight. Each light is cut out of the second one and laid over the first, as strong as it shines. */
/* which holes stand open for a note: from the far end upwards, register by register */
void Sky::holes(int ney, int key, bool o[6])
{
    static constexpr int OPEN[13] = { 0, 1, 1, 2, 3, 3, 4, 5, 5, 6, 6, 6, 0 }; const int h = juce::jmax(0, key - ww::alive::BOTTOM[ney]), up = h < 13 ? h : h < 20 ? h - 12 : (h - 19) % 12;
    for (int i = 0; i < 6; i++) o[i] = key >= 0 && i >= 6 - OPEN[up]; if (key >= 0 && OPEN[up] == 0) o[5] = false;
}
void Sky::fit(const pics::Rgb &a, const pics::Rgb &b)
{
    const float s = (float)a.w / 1500.0f; std::vector<juce::Image> made((size_t)LAMPS + 1), half_((size_t)LAMPS); float lin[256]; for (int i = 0; i < 256; i++) lin[i] = std::pow((float)i / 255, 2.2f);
    pics::each(LAMPS + 1, [&](int l) {
        if (l == LAMPS) {      /* what the sun gains by the player's breath: only light, black is nothing */
            const int n = juce::jmax(8, juce::roundToInt(428 * s)); const auto c = pics::sized("corona_jpg", n, n); auto im = pics::blank(n, n); const juce::Image::BitmapData o(im, juce::Image::BitmapData::writeOnly);
            for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { const uint8_t *q = &c.p[(size_t)((y * n + x) * 3)]; const int m = juce::jmax(q[0], q[1], q[2]); if (m > 3) ((juce::PixelARGB *)o.getPixelPointer(x, y))->setARGB((uint8_t)m, q[0], q[1], q[2]); }
            made[(size_t)l] = im; return; }
        const bool ring = l < BEADS, bead = l >= BEADS && l < HOLES, hole = l >= HOLES && l < NAMES, small = ring && l % 2; const int n = l - NAMES;
        const juce::Point<float> c = ring ? juce::Point<float>(STONE_X[l], STONE_Y[l]) : bead ? juce::Point<float>(BEAD_X[l - BEADS], BEAD_Y) : hole ? juce::Point<float>(HOLE_X[l - HOLES], HOLE_Y[l - HOLES]) : juce::Point<float>(NAME_X[n], NAME_Y[n]);
        const float half = n < 0 ? 0 : n == 0 ? 44.f : n == 1 ? 72.f : 80.f, side = small ? 44.f : 80.f; const auto r = juce::Rectangle<float>(ring ? side : bead ? 96.f : hole ? 104.f : 2 * half, ring ? side : bead ? 66.f : hole ? 100.f : 60.f).withCentre(c);
        const auto q = r.transformedBy(juce::AffineTransform::scale(s)).getSmallestIntegerContainer().getIntersection({ 0, 0, a.w, a.h }); auto im = pics::blank(q.getWidth(), q.getHeight()), em = pics::blank(q.getWidth(), q.getHeight()); lamp[l].box = q.toFloat() / s; const juce::Image::BitmapData o(im, juce::Image::BitmapData::writeOnly), h(em, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < q.getHeight(); y++) for (int x = 0; x < q.getWidth(); x++) {
            const size_t i = (size_t)(((y + q.getY()) * a.w + x + q.getX()) * 3); const uint8_t *A = &a.p[i], *B = &b.p[i]; const int most = juce::jmax(std::abs(B[0] - A[0]), std::abs(B[1] - A[1]), std::abs(B[2] - A[2])); if (most < 3) continue;
            const float X = ((float)(x + q.getX()) + .5f) / s, Y = ((float)(y + q.getY()) + .5f) / s, dx = X - c.x, dy = Y - c.y; float w;
            if (small) w = 1 - sm(10, 21, std::hypot(dx, dy)); else if (ring) { float t = std::atan2(X - SUN_X, SUN_Y - Y) / juce::MathConstants<float>::twoPi * 12 - (float)(l / 2); t -= 12 * std::round(t / 12); w = (1 - sm(.30f, .50f, std::abs(t))) * (1 - sm(23, 39, std::hypot(dx, dy))); }
            else if (bead) w = 1 - sm(13, 32, std::hypot(dx * .68f, dy)); else if (hole) w = (1 - sm(28, 48, std::hypot(dx, dy))) * (1 - sm(36, 41, std::abs(dx))); else w = (1 - sm(half - 14, half, std::abs(dx))) * (1 - sm(18, 29, std::abs(dy)));
            const float on = sm(2, 18, (float)most) * w; const int A8 = juce::jlimit(0, 255, juce::roundToInt(255 * on)); ((juce::PixelARGB *)o.getPixelPointer(x, y))->setARGB((uint8_t)A8, (uint8_t)juce::jmin(A8, (int)((float)B[0] * on)), (uint8_t)juce::jmin(A8, (int)((float)B[1] * on)), (uint8_t)juce::jmin(A8, (int)((float)B[2] * on)));
            /* half alight is not half white: an ember is deep orange first */
            uint8_t e[3]; for (int k = 0; k < 3; k++) { static constexpr float SHARE[3] = { .52f, .20f, .07f }; const float d = lin[B[k]] - lin[A[k]], c1 = d > 0 ? lin[A[k]] + SHARE[k] * d : lin[A[k]] + .5f * d; e[k] = (uint8_t)juce::jlimit(0, A8, (int)(255 * std::pow(c1, 1 / 2.2f) * on)); }
            ((juce::PixelARGB *)h.getPixelPointer(x, y))->setARGB((uint8_t)A8, e[0], e[1], e[2]); }
        made[(size_t)l] = im; half_[(size_t)l] = em; });
    for (int i = 0; i < LAMPS; i++) { lamp[i].light = pics::finished(made[(size_t)i]); lamp[i].ember = pics::finished(half_[(size_t)i]); }
    corona = pics::finished(made[(size_t)LAMPS]);
}
void Sky::Lamp::draw(juce::Graphics &g, float v) const { if (v < .004f || !light.isValid()) return; v = juce::jmin(1.0f, v); if (v < .996f) exact(g, ember, box.getPosition(), box.getWidth(), juce::jmin(1.0f, 2 * v)); if (v > .5f) exact(g, light, box.getPosition(), box.getWidth(), 2 * v - 1); }
int Sky::who(juce::Point<int> p)
{
    static const float HALF[3] = { 38, 62, 70 }; for (int i = 0; i < 3; i++) if (std::abs((float)p.x - NAME_X[i]) < HALF[i] && std::abs((float)p.y - NAME_Y[i]) < 40) return i;
    return -1;
}
Sky::Place Sky::onDisc(juce::Point<int> p, int *root)
{
    const float x = (float)p.x - SUN_X, y = (float)p.y - SUN_Y, r = std::hypot(x, y); if (r < RGLASS) return GLASS; if (r > 196) return NOWHERE;
    if (root != nullptr) *root = (juce::roundToInt(std::atan2(x, -y) / juce::MathConstants<float>::twoPi * 12) + 12) % 12;
    return RING;
}
void Sky::set(int pr, int v) { auto *p = panel.proc.param(pr); const float to = p->convertTo0to1((float)v); if (std::abs(to - p->getValue()) > 1e-6f) { swtd::gestureTouch(this, p); p->setValueNotifyingHost(to); } panel.say(juce::String(DEF[pr].name) + "   " + shownAs(pr, (float)v)); }
void Sky::mouseMove(const juce::MouseEvent &e)
{
    int root = 0; const auto at = onDisc(e.getPosition(), &root); const int h = at == NOWHERE ? who(e.getPosition()) : at == GLASS ? 100 : 200 + root; if (h == hover) return;
    hover = h; setMouseCursor(h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    if (h >= 200) panel.say(juce::String("ROOT   ") + noteName(root), 900); else if (h == 100) panel.say("MAQAM   " + shownAs(MAQAM, panel.proc.value(MAQAM)), 900); else if (h >= 0) panel.say(instName(h), 900);
}
void Sky::mouseExit(const juce::MouseEvent &) { hover = -1; }
void Sky::menu()
{
    juce::PopupMenu m; const int now = juce::roundToInt(panel.proc.value(MAQAM)); for (int i = 0; i < maqam::NSCALES; i++) m.addItem(1 + i, maqam::SCALES[i].name, true, i == now);
    juce::Component::SafePointer<Sky> me(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(juce::Rectangle<int>(120, 60).withCentre({ (int)SUN_X, (int)SUN_Y }))), [me](int r) { if (me != nullptr && r > 0) me->set(MAQAM, r - 1); });
}
void Sky::mouseDown(const juce::MouseEvent &e)
{
    int root = 0; const auto at = onDisc(e.getPosition(), &root);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(at == GLASS ? MAQAM : at == RING ? ROOT : INST)); return; }
    if (at == GLASS) menu(); else if (at == RING) set(ROOT, root); else if (const int i = who(e.getPosition()); i >= 0) panel.choose(i);
}
void Sky::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &w)
{
    const auto at = onDisc(e.getPosition()); if (at == NOWHERE) return; const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    const int pr = at == GLASS ? MAQAM : ROOT, n = pr == MAQAM ? maqam::NSCALES : 12; set(pr, ((juce::roundToInt(panel.proc.value(pr)) + (s > 0 ? 1 : -1)) % n + n) % n);
}
void Sky::light(int i, float to, float dt, float up, float down)
{
    auto &l = lamp[i]; l.v += (to - l.v) * juce::jmin(1.0f, dt * (to > l.v ? up : down)); if (std::abs(l.v - to) < 0.004f) l.v = to;
    if (std::abs(l.v - l.shown) > 0.008f || (l.v == to && l.shown != to)) { l.shown = l.v; repaint(l.box.getSmallestIntegerContainer().expanded(1)); }
}
void Sky::step(float dt)
{
    const int inst = juce::roundToInt(panel.proc.value(INST)); const bool all = panel.proc.value(SPLIT) > .5f; int plays = -1; float breath = 0; for (int i = 0; i < 3; i++) if (const float b = panel.proc.breathOf(i); b > juce::jmax(.004f, breath)) { breath = b; plays = i; }
    for (int i = 0; i < 3; i++) light(NAMES + i, i == plays || (!all && i == inst) ? 1.0f : 0.0f, dt, 14, 8);      /* SPLIT: the one that plays burns */
    const int key = plays >= 0 ? panel.proc.fingered(plays) : -1; bool open[6]; holes(juce::jmax(0, plays), key, open); bool shut = key >= 0; for (bool o : open) shut = shut && !o;      /* all holes covered, the lowest tones: they glow dark red under the fingers, so every tone shows */
    for (int k = 0; k < 6; k++) light(HOLES + k, (open[k] || shut) && plays >= 0 ? (shut ? 0.42f : juce::jmin(1.0f, 0.40f + 0.80f * breath)) * juce::jmin(1.0f, breath * 12) : 0.0f, dt, 24, 8);
    const auto &sc = maqam::SCALES[juce::roundToInt(panel.proc.value(MAQAM))]; const int root = juce::roundToInt(panel.proc.value(ROOT)); const bool on = panel.proc.value(SCALE) > .5f; const uint32_t now = panel.proc.sounding(); uint32_t in = 0;
    for (float c : sc.c) in |= 1u << (((juce::roundToInt(((float)root * 100 + sc.root + c) / 50)) % 24 + 24) % 24);
    for (int i = 0; i < 24; i++) light(i, (now >> i & 1) ? 1.0f : (in >> i & 1) ? (on ? (i == 2 * root ? 0.80f : 0.62f) : 0.14f) : 0.0f, dt, 22, 6);
    for (int i = 0; i < 4; i++) light(BEADS + i, panel.beads[i]->on() ? 0.92f : 0.0f, dt, 16, 16);
    const float hot = juce::jmin(1.0f, breath * 1.15f); heat += (hot - heat) * juce::jmin(1.0f, dt * (hot > heat ? 5 : 1.8f)); if (std::abs(heat - hot) < .004f) heat = hot; if (std::abs(heat - heatShown) > .02f || (heat == hot && heatShown != hot)) { heatShown = heat; repaint(juce::Rectangle<float>(430, 430).withCentre({ SUN_X, SUN_Y }).getSmallestIntegerContainer()); }
    const int d = root + 16 * juce::roundToInt(panel.proc.value(MAQAM)) + (on ? 4096 : 0) + (panel.proc.value(WHITE) > .5f ? 8192 : 0); if (d != seenDisc) { seenDisc = d; repaint(juce::Rectangle<float>(270, 270).withCentre({ SUN_X, SUN_Y }).getSmallestIntegerContainer()); }
}
void Sky::paint(juce::Graphics &g)
{
    const auto clip = g.getClipBounds(); g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality);
    if (heatShown > .004f && corona.isValid() && clip.toFloat().intersects(juce::Rectangle<float>(428, 428).withCentre({ SUN_X, SUN_Y }))) exact(g, corona, { SUN_X - 214, SUN_Y - 214 }, 428, .85f * heatShown);
    for (auto &l : lamp) if (l.shown > 0.004f && clip.toFloat().intersects(l.box)) l.draw(g, l.shown);
    if (!clip.toFloat().intersects(juce::Rectangle<float>(270, 270).withCentre({ SUN_X, SUN_Y }))) return;
    /* in the dark of the sun: the tones of the scale bright, the others dim */
    const auto &sc = maqam::SCALES[juce::roundToInt(panel.proc.value(MAQAM))]; const int root = juce::roundToInt(panel.proc.value(ROOT)); const bool on = panel.proc.value(SCALE) > .5f, white = panel.proc.value(WHITE) > .5f; uint32_t in = 0; for (float c : sc.c) in |= 1u << (((juce::roundToInt(((float)root * 100 + sc.root + c) / 50)) % 24 + 24) % 24);
    for (int i = 0; i < 12; i++) { const float a = (float)i * juce::MathConstants<float>::twoPi / 12; const bool yes = in >> (2 * i) & 1; g.setColour(SILVER.withAlpha(yes ? (on ? .97f : .66f) : .56f)); panel.write(g, noteName(i), { SUN_X + RNAME * std::sin(a), SUN_Y - RNAME * std::cos(a) }, 18.5f, .02f); }
    panel.hotText(g, sc.name, juce::Rectangle<float>(166, 44).withCentre({ SUN_X, SUN_Y - 14 }), 37, .085f, on ? 1.0f : .45f); g.setColour(SILVER.withAlpha(on ? .95f : .70f)); panel.write(g, on ? "ON " + juce::String(noteName(root)) : "SCALE OFF", { SUN_X, SUN_Y + 26 }, 17, .11f); if (on && white) panel.write(g, "WHITE KEYS", { SUN_X, SUN_Y + 48 }, 13.5f, .06f);
}

/* ---- the wind */
Air::Air() : juce::Thread("WUESTENWIND air") { setInterceptsMouseClicks(false, false); setAccessible(false); }
Air::~Air() { signalThreadShouldExit(); notify(); stopThread(3000); }
void Air::load()
{
    const auto a = pics::sized("air_png", hot::Wind::FW, hot::Wind::FH); const size_t m = (size_t)(hot::Wind::FW * hot::Wind::FH); w.free_.resize(m); w.light.resize(m); for (size_t i = 0; i < m; i++) { w.free_[i] = a.p[3 * i]; w.light[i] = a.p[3 * i + 1]; }
    w.start(); veilSoft = pics::blank(hot::Wind::FW, hot::Wind::FH);
}
void Air::work()
{
    const double a = juce::Time::getMillisecondCounterHiRes(); w.step(juce::jlimit(0.0f, 0.1f, due), to); w.makeVeil();
    { const juce::Image::BitmapData b(veilSoft, juce::Image::BitmapData::writeOnly); for (int y = 0; y < veilSoft.getHeight(); y++) std::memcpy(b.getLinePointer(y), &w.veil[(size_t)(y * veilSoft.getWidth())], (size_t)veilSoft.getWidth() * 4); }
    cost += juce::Time::getMillisecondCounterHiRes() - a; ++frames;
}
void Air::run()
{
    load(); if (threadShouldExit()) return;
    work(); state = DONE;
    while (!threadShouldExit()) { wait(-1); if (threadShouldExit()) return; if (state == ASKED) { work(); state = DONE; } }
}
void Air::take() { veil = pics::finished(veilSoft); any = true; grainsShown = (int)w.g.size(); }
/* breath is wind. Without it a breeze goes on for a while, then the air stands still and nothing is worked out any more, until somebody plays or moves the mouse. */
void Air::tick(float dt, float breath, bool looked)
{
    clock += dt; due += dt; if (breath > .02f) calm = 8; else if (looked) calm = juce::jmax(calm, 6.0f); else calm = juce::jmax(0.0f, calm - dt); if (any) greet = juce::jmax(0.0f, greet - dt);
    const float want = breath > .02f ? .28f + .50f * juce::jmin(1.0f, breath) + .08f * (float)std::sin(clock * 2.1) + .06f * (float)std::sin(clock * 5.3) : greet > 0 ? .55f : calm > 0 ? .10f + .05f * (float)std::sin(clock * 1.3) : 0.0f;
    if (still) { if (state == NOTYET) { load(); state = FREE; } to = want; work(); due = 0; take(); return; }
    if (!isShowing() && !unseen) return;
    if (state == NOTYET && !isThreadRunning()) { startThread(juce::Thread::Priority::low); return; }
    if (state == DONE) { take(); state = FREE; getParentComponent()->repaint(); }
    if (state == FREE && due > juce::jlimit(.038f, .4f, pace) && (want > 0 || awake() || grainsShown > 0)) { to = want; if (calm <= 0 && w.gust < .008f) w.gust = 0; state = ASKED; notify(); due = 0; }
}
void Air::paint(juce::Graphics &g) { if (!veil.isValid() || grainsShown + (w.gust > .004f) == 0) return; g.setOpacity(1); g.setImageResamplingQuality(SMOOTH); g.drawImage(veil, getLocalBounds().toFloat());
    if (g.getClipBounds().getHeight() > hot::Wind::FH / 2) pace += (.0025f * (float)(juce::Time::getMillisecondCounterHiRes() - began) - pace) * .2f; }      /* never more than four tenths of the window's time: a slow computer gets fewer pictures */

Breath::Breath(Panel &p) : swtd::BreathKey(p.proc.blower, "WHAT BLOWS THE NEY"), panel(p) {}
void Breath::draw(juce::Graphics &g, const juce::String &says, float level, bool over)
{
    const float x = (float)getWidth() * .5f; g.setColour(SILVER.withAlpha(over ? 1.f : .96f)); for (float d : { -.35f, .35f }) panel.write(g, "BREATH", { x + d, 14.8f }, 19, .06f);      /* (as heavy as the names in the picture) */
    panel.hotText(g, says, juce::Rectangle<float>((float)getWidth() - 8, 40).withCentre({ x, 102.f }), 22, .06f, 1); if (level >= 0) thread(g, { x - 52, 102.f + 24, 104, 2.4f }, level, SILVER.withAlpha(.20f), EMBER, INK);
}
Panel::Panel(WuestenwindProcessor &p) : proc(p), window(*this), blows(*this)
{
    setSize(W, H); setOpaque(true);
    { const auto m = pics::data("KufamMedium_ttf"); face = juce::Typeface::createSystemTypefaceFor(m.getData(), m.getSize()); }
    window.setBounds(0, 0, W, 540); addAndMakeVisible(window);
    auto bead = [&](int pr, juce::Rectangle<int> r) { addAndMakeVisible(beads.add(new Bead(*this, pr, r))); }; bead(SCALE, { 699, 20, 92, 30 }); bead(WHITE, { 799, 20, 144, 30 }); bead(SPLIT, { 951, 20, 86, 30 }); bead(MPE, { 1045, 20, 74, 30 });
    for (int i = 0; i < 11; i++) { auto *c = controls.add(new Control(*this, i, rowK[i])); c->setBounds(juce::roundToInt(KNOB_X[i]) - Control::SIDE / 2, juce::roundToInt(KNOB_Y[i]) - Control::SIDE / 2, Control::SIDE, Control::SIDE); addAndMakeVisible(c); }
    air.setBounds(0, 0, W, H); addAndMakeVisible(air);
    help.withZoom().withManual(kManual, juce::String::fromUTF8("W\xc3\x9cSTENWIND")); help.setBounds(310, 22, 28, 28); addAndMakeVisible(help); kofi.setBounds(346, 22, 28, 28); addAndMakeVisible(kofi);
    blows.setBounds((int)KNOB_X[5] - 74, 706, 148, 142); addAndMakeVisible(blows);
    entry.setBounds(NAME.reduced(2, 4)); entry.setFont(font(21)); entry.setJustification(juce::Justification::centred); entry.setInputRestrictions(24); entry.setSelectAllWhenFocused(true); entry.setTextToShowWhenEmpty("NAME", EMBER.withAlpha(0.4f));
    entry.setColour(juce::TextEditor::backgroundColourId, Colour(0xff120a08)); entry.setColour(juce::TextEditor::outlineColourId, EMBER.withAlpha(0.5f)); entry.setColour(juce::TextEditor::focusedOutlineColourId, EMBER); entry.setColour(juce::TextEditor::textColourId, INK); entry.setColour(juce::TextEditor::highlightColourId, EMBER.withAlpha(0.35f)); entry.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    entry.onReturnKey = [this] { done(true); }; entry.onEscapeKey = [this] { done(false); }; addChildComponent(entry);
    startTimerHz(60);
}
/* the knobs in four groups: a click on their names brings them near */
std::vector<szoom::Section> Panel::sections()
{
    std::vector<szoom::Section> v; for (auto q : { std::pair<int, int> { 0, 2 }, { 3, 5 }, { 6, 8 }, { 9, 10 } }) { const float x = KNOB_X[q.first] - 72, w = KNOB_X[q.second] - KNOB_X[q.first] + 144, y = KNOB_Y[q.first]; v.push_back({ { x, y - 104, w, 176 }, { x + 4, y - 99, w - 8, 22 } }); }
    return v;
}
void Panel::fit(double s)
{
    if (std::abs(s - px) < 1e-4) return;
    px = s; auto at = [s](double v) { return juce::jmax(1, juce::roundToInt(v * s)); }; const int w = at(W), h = at(H), cell = at(Control::SIDE);
    pics::each(4, [&](int i) { if (i == 0) dark = pics::sized("panel_jpg", w, h); else if (i == 1) lit = pics::sized("lit_jpg", w, h); else if (i == 2) turns = pics::sized("turns_jpg", at(11 * 84), at(NTURNS * 84)); else {
        const auto im = pics::load("pointer_png").convertedToFormat(juce::Image::ARGB); const juce::Image::BitmapData q(im, juce::Image::BitmapData::readOnly); const int mw = im.getWidth(), mh = im.getHeight(); std::vector<uint8_t> c((size_t)(mw * mh * 4)); size_t k = 0;
        for (int y = 0; y < mh; y++) for (int x = 0; x < mw; x++) { const auto &z = *(const juce::PixelARGB *)q.getPixelPointer(x, y); c[k++] = z.getRed(); c[k++] = z.getGreen(); c[k++] = z.getBlue(); c[k++] = z.getAlpha(); }
        pointer.w = at(37 * 84); pointer.h = at(84); pointer.p.resize((size_t)(pointer.w * pointer.h * 4)); pics::scale(c.data(), mw, mh, mw * 4, pointer.p.data(), pointer.w, pointer.h, 4); } });
    knobSize = cell; window.fit(dark, lit); back = pics::finished(pics::image(dark)); for (auto *k : controls) k->drawn = -1; repaint();
}
void Panel::hotText(juce::Graphics &g, const juce::String &t, juce::Rectangle<float> r, float h, float kern, float level) const
{
    r.translate(0, .14f * h);      /* the capitals stand in the middle, not the line with its descenders */
    auto f = font(h, kern); const float w = juce::GlyphArrangement::getStringWidth(f, t); if (w > r.getWidth()) f = f.withHeight(f.getHeight() * juce::jmax(.5f, r.getWidth() / w)); g.setFont(f);
    /* its glow: the writing twice out of focus, kept until it says something else */
    const float k = juce::jlimit(.5f, 1.5f, (float)px * .5f), rim = 16; const juce::String key = t + "/" + juce::String(f.getHeight(), 1) + "/" + juce::String(k, 2); auto *at = &glows[0]; for (auto &q : glows) { if (q.key == key) { at = &q; break; } if (q.used < at->used) at = &q; }
    if (at->key != key) {
        const int gw = juce::roundToInt((juce::jmin(w, r.getWidth()) + 2 * rim) * k), gh = juce::roundToInt((h + 2 * rim) * k); auto soft = pics::blank(gw, gh); { juce::Graphics q(soft); q.addTransform(juce::AffineTransform::scale(k)); q.setFont(f); q.setColour(juce::Colours::white); q.drawText(t, juce::Rectangle<float>(0, 0, (float)gw / k, (float)gh / k), juce::Justification::centred, false); }
        const size_t n = (size_t)(gw * gh); std::vector<float> a(n), sum(n); juce::Image::BitmapData b(soft, juce::Image::BitmapData::readWrite); for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) a[(size_t)(y * gw + x)] = (float)b.getPixelPointer(x, y)[juce::PixelARGB::indexA];
        auto blur = [&](float sigma) { std::vector<float> c((size_t)(2 * (int)(3 * sigma) + 1)), z(n); const int R = (int)c.size() / 2; float all = 0; for (int i = -R; i <= R; i++) all += c[(size_t)(i + R)] = std::exp(-.5f * (float)(i * i) / (sigma * sigma)); for (auto &v : c) v /= all;
            for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { float v = 0; for (int i = juce::jmax(-R, -x); i <= juce::jmin(R, gw - 1 - x); i++) v += c[(size_t)(i + R)] * a[(size_t)(y * gw + x + i)]; z[(size_t)(y * gw + x)] = v; }
            for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { float v = 0; for (int i = juce::jmax(-R, -y); i <= juce::jmin(R, gh - 1 - y); i++) v += c[(size_t)(i + R)] * z[(size_t)((y + i) * gw + x)]; sum[(size_t)(y * gw + x)] += v * (sigma < 3 * k ? .75f : 1.05f); } }; blur(1.7f * k); blur(5.0f * k);
        for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { const int v = (int)juce::jmin(255.0f, sum[(size_t)(y * gw + x)]); ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB((uint8_t)v, (uint8_t)v, (uint8_t)(v * 74 / 255), (uint8_t)(v * 24 / 255)); }
        at->key = key; at->im = pics::finished(soft); }
    at->used = ++glowClock; g.setOpacity(level); g.drawImage(at->im, juce::Rectangle<float>((float)at->im.getWidth() / k, (float)at->im.getHeight() / k).withCentre(r.getCentre()));
    g.setColour(INK.interpolatedWith(juce::Colours::white, .25f).withAlpha(level)); g.drawText(t, r, juce::Justification::centred, false);
}
void Panel::write(juce::Graphics &g, const juce::String &t, juce::Point<float> c, float h, float kern, float most) const
{
    auto f = font(h, kern); float w = juce::GlyphArrangement::getStringWidth(f, t) - kern * h; if (w > most) { f = f.withHeight(f.getHeight() * most / w); h *= most / w; w = most; }
    juce::GlyphArrangement a; a.addLineOfText(f, t, c.x - w * .5f, c.y + .335f * h); a.draw(g);
}
void Panel::paint(juce::Graphics &g)
{
    air.began = juce::Time::getMillisecondCounterHiRes();
    if (back.isValid()) exact(g, back, {}, W, 1); else g.fillAll(NIGHT);
    if (!g.getClipBounds().intersects(DISPLAY)) return;
    hotText(g, shown >= 0 ? juce::String(DEF[shown].name) + "   " + shownAs(shown, proc.value(shown)) : note.isNotEmpty() ? note : soundName(), NAME.toFloat().reduced(2, 0), 22, 0.07f, 1);
    auto arrow = [&](juce::Rectangle<int> b, float d) { const auto c = b.getCentre().toFloat(); juce::Path p; p.addTriangle(c.x - d * 5, c.y - 7, c.x - d * 5, c.y + 7, c.x + d * 6, c.y); g.setColour(Colour(0xffff4a18).withAlpha(.042f)); for (float w = 1.5f; w < 17; w += 1.5f) g.strokePath(p, juce::PathStrokeType(w, juce::PathStrokeType::curved)); g.setColour(INK); g.fillPath(p); };
    arrow(PREV, -1); arrow(NEXT, 1); hotText(g, entry.isVisible() ? "OK" : "SAVE", SAVE.toFloat(), 14.5f, 0.05f, .95f);
}
void Panel::show(int p) { shown = p; repaint(DISPLAY.expanded(2)); }
void Panel::say(const juce::String &t, double ms) { note = t; noteEnd = juce::Time::getMillisecondCounterHiRes() + ms; repaint(DISPLAY.expanded(2)); }
void Panel::choose(int i)
{
    if (auto *q = proc.param(SPLIT); q->getValue() > .5f) { swtd::gestureTouch(this, q); q->setValueNotifyingHost(0); }      /* one ney alone */
    auto *p = proc.param(INST); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->convertTo0to1((float)i)); say(instName(i));
}
/* the row: the built-in sounds, then the player's own */
void Panel::step(int d)
{
    done(false); const auto own = userpresets::names(); const int f = proc.getNumPrograms(), n = f + own.size(); const auto u = proc.userName(); const int at = u.isNotEmpty() && own.contains(u) ? f + own.indexOf(u) : proc.program.load(), to = (at + d + n) % n;
    if (to < f) proc.setCurrentProgram(to); else userpresets::load(proc, own[to - f]);
}
void Panel::askName() { entry.setText(proc.userName(), false); entry.setVisible(true); entry.grabKeyboardFocus(); repaint(DISPLAY); }
void Panel::done(bool keep)
{
    if (!entry.isVisible()) return;
    const auto t = entry.getText(); if (keep && t.trim().isEmpty()) return;
    entry.setVisible(false); repaint(DISPLAY);
    if (keep) { note = userpresets::save(proc, t, proc.userName()).isNotEmpty() ? "SAVED" : "NOT SAVED"; noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; }
}
void Panel::menu()
{
    enum { ASK = 1, OVER, DEL, OPEN, FACTORY = 100, OWN = 1000 }; const auto u = proc.userName(); const auto own = userpresets::names(); juce::PopupMenu m;
    for (int i = 0; i < proc.getNumPrograms(); i++) m.addItem(FACTORY + i, proc.getProgramName(i), true, u.isEmpty() && i == proc.program);
    if (!own.isEmpty()) { m.addSectionHeader("YOUR SOUNDS"); for (int i = 0; i < own.size(); i++) m.addItem(OWN + i, own[i], true, own[i] == u); }
    m.addSeparator(); if (u.isNotEmpty()) m.addItem(OVER, "Save \"" + u + "\""); m.addItem(ASK, "Save as..."); if (u.isNotEmpty() && own.contains(u)) { juce::PopupMenu d; d.addItem(DEL, "Yes, delete it"); m.addSubMenu("Delete \"" + u + "\"", d); } m.addItem(OPEN, "Open the folder");
    juce::Component::SafePointer<Panel> me(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(DISPLAY)), [me, own, u](int r) {
        if (me == nullptr || r == 0) return;
        auto &p = me->proc;
        if (r >= OWN) userpresets::load(p, own[r - OWN]);
        else if (r >= FACTORY) p.setCurrentProgram(r - FACTORY);
        else if (r == ASK) me->askName();
        else if (r == OVER) { me->note = userpresets::save(p, u, u).isNotEmpty() ? "SAVED" : "NOT SAVED"; me->noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; me->repaint(DISPLAY); }
        else if (r == DEL) { userpresets::file(u).moveToTrash(); p.setCurrentProgram(p.program); }
        else if (r == OPEN) { userpresets::folder().createDirectory(); userpresets::folder().startAsProcess(); }
    });
}
juce::String Panel::at(juce::Point<int> p) const { return SAVE.contains(p) ? "SAVE" : NAME.contains(p) ? "THE DISPLAY" : ""; }
void Panel::mouseDown(const juce::MouseEvent &e)
{
    const auto at = e.getPosition();
    if (SAVE.contains(at)) { if (entry.isVisible()) done(true); else askName(); }
    else if (PREV.contains(at)) step(-1);
    else if (NEXT.contains(at)) step(1);
    else if (DISPLAY.contains(at)) menu();
    else done(false);
}
void Help::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1.5f); if (isMouseOver()) { g.setColour(EMBER.withAlpha(.30f)); g.fillEllipse(c); }
    g.setColour(SILVER.withAlpha(.92f)); g.drawEllipse(c.reduced(.8f), 1.8f); if (auto *p = dynamic_cast<Panel *>(getParentComponent())) p->write(g, "?", c.getCentre(), 18, 0);
}
void Cup::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1.5f); if (isMouseOver()) { g.setColour(EMBER.withAlpha(.30f)); g.fillEllipse(c); } g.setColour(SILVER.withAlpha(.92f)); g.drawEllipse(c.reduced(.8f), 1.9f);
    const float w = c.getWidth() * .54f, h = w * 14 / 16; const auto b = c.withSizeKeepingCentre(w, h).translated(.6f, .6f); const auto tf = juce::AffineTransform::scale(w / 16, h / 14).translated(b.getX(), b.getY()); juce::Path cup, handle;
    cup.startNewSubPath(1.2f, 3.6f); cup.lineTo(11.8f, 3.6f); cup.lineTo(11.8f, 8.0f); cup.quadraticTo(11.8f, 12.2f, 8.0f, 12.2f); cup.lineTo(5.0f, 12.2f); cup.quadraticTo(1.2f, 12.2f, 1.2f, 8.0f); cup.closeSubPath(); cup.addRoundedRectangle(0.4f, 2.4f, 12.2f, 1.5f, 0.75f);
    handle.startNewSubPath(12, 4.8f); handle.lineTo(13.2f, 4.8f); handle.quadraticTo(15.0f, 4.8f, 15.0f, 6.4f); handle.quadraticTo(15.0f, 8.1f, 13.2f, 8.1f); handle.lineTo(12, 8.1f); g.fillPath(cup, tf); g.strokePath(handle, juce::PathStrokeType(1.7f * w / 16), tf);
}
void Panel::tick(float dt)
{
    clock += dt; const auto m = getMouseXYRelative(); const bool looked = m != mouse && getLocalBounds().contains(m); mouse = m; float breath = 0; for (int i = 0; i < 3; i++) breath = juce::jmax(breath, proc.breathOf(i));
    window.step(dt); blows.tick(); air.tick(dt, breath, looked);
    for (auto *c : controls) { auto *p = proc.param(c->param); if (std::abs(p->getValue() - c->drawn) > 1e-5f) { c->repaint(); if (c->param == shown) repaint(DISPLAY); } else if (proc.midiLearn.isLearning(p->getParameterIndex())) c->repaint(); }
    if (note.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > noteEnd) { note = {}; repaint(DISPLAY); }
    if (seen != soundName()) { seen = soundName(); repaint(DISPLAY); }
}
void Panel::timerCallback() { const double now = juce::Time::getMillisecondCounterHiRes(); const float dt = last > 0 ? (float)juce::jlimit(0.001, 0.05, (now - last) * 0.001) : 0.016f; last = now; tick(dt); }

WuestenwindEditor::WuestenwindEditor(WuestenwindProcessor &p) : AudioProcessorEditor(p), panel(p), zoom(*this, panel, Panel::W, Panel::H, INK, NIGHT), proc(p)
{
    addAndMakeVisible(panel); zoom.setSections(Panel::sections());
    setResizable(true, true); setResizeLimits(Panel::W * 2 / 5, Panel::H * 2 / 5, Panel::W * 2, Panel::H * 2); getConstrainer()->setFixedAspectRatio((double)Panel::W / Panel::H);
    const bool kept = proc.uiScale > 0.1; double s = kept ? proc.uiScale : winsize::last(0);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; const double part = s > 0.1 ? 0.92 : 0.70, most = juce::jmin(a.getWidth() * part / Panel::W, a.getHeight() * part / Panel::H); s = s > 0.1 ? juce::jmin(s, most) : juce::jmin(1.0, most); }
    if (s <= 0.1) s = 0.8;
    s = juce::jlimit(0.4, 2.0, s); setSize(juce::roundToInt(Panel::W * s), juce::roundToInt(Panel::H * s)); ready = true; sharp();
    tips = std::make_unique<swtd::Tips>(this, "wuestenwind", kTips);
    tips->setFinder([this](juce::Component &c, juce::Point<int> at) {
        swtd::Found f; if (auto *k = dynamic_cast<ww_ui::Control *>(&c)) { f.param = proc.param(k->param); f.label = DEF[k->param].name; }
        else if (auto *b = dynamic_cast<ww_ui::Bead *>(&c)) f.label = DEF[b->param].name;
        else if (&c == &panel.window) f.label = Sky::onDisc(at) != Sky::NOWHERE ? "THE DISC" : "THE NEYS";
        else if (&c == &panel.blows) f.label = "BREATH";
        else if (&c == &panel) f.label = panel.at(at);
        return f; });
    values = std::make_unique<swtd::ValueEntry>(this, *tips);
    welcome::firstRun("WUESTENWIND", false);
    if (welcome::pending("WUESTENWIND")) {
        welcome::Card::Info i; i.plugin = "WUESTENWIND"; i.title = juce::String::fromUTF8("W\xc3\x9cSTENWIND"); i.signature = { "CARAVAN", "NIGHT DUNES", "DEEP WELL" }; i.glow = EMBER;
        card = std::make_unique<welcome::Card>(i); card->onClose = [me = juce::Component::SafePointer<WuestenwindEditor>(this)] { if (me != nullptr) me->card.reset(); }; addAndMakeVisible(*card); card->setBounds(getLocalBounds());
    }
}
WuestenwindEditor::~WuestenwindEditor() { stopTimer(); if (proc.uiScale > 0.1) winsize::remember(proc.uiScale); }
double WuestenwindEditor::wanted() const
{
    double screen = 1; if (auto *d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) screen = d->scale;
    return juce::jlimit(0.3, 2.5, (double)getWidth() / Panel::W * screen * (double)juce::jmax(0.1f, juce::Component::getApproximateScaleFactorForComponent(this)));
}
void WuestenwindEditor::timerCallback()      /* also when the window moves to a screen with other pixels; under a section zoom the pictures are made larger, once it has arrived */
{
    const double s = wanted(), at = zoom.zoomedSection() < 0 ? s : juce::jlimit(s, juce::jmax(s, 2.0), s * panel.getTransform().mat00 * Panel::W / juce::jmax(1, getWidth()));
    if (std::abs(at - nearBefore) < 1e-4 || nearBefore <= 0) panel.fit(at);
    nearBefore = at; startTimer(150);
}
void WuestenwindEditor::resized()
{
    const float s = (float)getWidth() / (float)Panel::W; panel.setTopLeftPosition(0, 0); zoom.resized(); if (card != nullptr) card->setBounds(getLocalBounds());
    if (ready) { proc.uiScale = s; startTimer(160); }       /* while it is drawn larger the pictures only stretch */
}
