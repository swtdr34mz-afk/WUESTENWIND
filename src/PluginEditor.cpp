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

/* the layout is that of tools/design/heat.py and heat_assets.py */
namespace {
const Colour AMBER(0xffff9a2e), INK(0xffffd27a), BURNT(0xff1c0b04);      /* one light for everything that shines: embers; what is not lit is burnt into the wood */
constexpr int rowK[11] = { REED, SLIDE, AIR, LIFE, WOOD, VIB, RATE, WARM, ROOM, SIZE, VOL };
const juce::Rectangle<int> DISPLAY(1160, 15, 306, 38), PREV(1162, 15, 44, 38), NEXT(1354, 15, 44, 38), SAVE(1398, 15, 62, 38), NAME(1206, 15, 148, 38);
constexpr float DX = DISC[0], DY = DISC[1], RSTONE = DISC[3], RNAME = DISC[4], RGLASS = DISC[5], SQUASH = .974f, COAL_X[4] = { 735, 831, 983, 1076 }, COAL_Y = 34;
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
/* what the picture's dark edges leave of the light at a place (tools/design/heat_assets.py) */
float edge(float x, float y) { const float a = x / 1500 - .5f, b = y / 960 - .5f, v = 1 - .75f * hot::sm(.36f, .95f, std::sqrt(a * a * 1.15f + b * b * 1.1f) * 1.35f); return hot::tone(.5f * v) / hot::tone(.5f); }
float stoneX(int i, float r = RSTONE) { return DX + r * std::sin((float)i * juce::MathConstants<float>::twoPi / 24); }
float stoneY(int i, float r = RSTONE) { return DY - r * SQUASH * std::cos((float)i * juce::MathConstants<float>::twoPi / 24) - 3.5f; }
}

Control::Control(Panel &p, int i, int pr) : param(pr), panel(p), index(i), shade(edge(KNOB_X[i], KNOB_Y) * (0.95f + 0.10f * (float)((pr * 37 + 11) % 26) / 25.0f)) { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setTitle(DEF[pr].name); }
bool Control::hitTest(int x, int y) { return juce::Point<float>((float)x, (float)y).getDistanceFrom({ SIDE * .5f, SIDE * .5f + 1 }) < 50.0f; }
/* the light stands still, the grain turns; no knob has the grain of its neighbour. The embers glow as far as the value goes. */
void Control::make(float v)
{
    drawn = v; const int n = madeFor = panel.knobSize; const auto &L = panel.knobLight, &A = panel.knobAlpha, &G = panel.grain, &P = panel.pointer, &Q = panel.pointerAlpha; const int m = L.w; if (n < 4 || m < 4) return;
    const float u = (float)SIDE / (float)n, k = (float)m / KNOB_AXIS[2], ax = KNOB_AXIS[0] * k, ay = KNOB_AXIS[1] * k, turn = juce::degreesToRadians(v * 270.0f - 135.0f), cs = std::cos(turn), sn = std::sin(turn), own = turn + 2.399f * (float)index, co = std::cos(own), so = std::sin(own), flip = index % 2 ? -1.0f : 1.0f; const int off = (n - m) / 2;
    auto b = pics::blank(n, n), e = pics::blank(n, n);
    auto tap = [m](const pics::Rgb &im, float x, float y, float *o) { x = juce::jlimit(0.0f, (float)m - 1.01f, x); y = juce::jlimit(0.0f, (float)m - 1.01f, y); const int i = (int)x, j = (int)y; const float p = x - (float)i, q = y - (float)j; const uint8_t *a = &im.p[(size_t)((j * m + i) * 3)], *c = a + m * 3; for (int z = 0; z < 3; z++) o[z] = ((float)a[z] * (1 - p) + (float)a[z + 3] * p) * (1 - q) + ((float)c[z] * (1 - p) + (float)c[z + 3] * p) * q; };
    {
        const juce::Image::BitmapData bd(b, juce::Image::BitmapData::writeOnly), ed(e, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
            const float dx = ((float)x + .5f) * u - SIDE * .5f, dy = ((float)y + .5f) * u - SIDE * .5f - 1, d = std::sqrt(dx * dx + dy * dy); const int i = x - off, j = y - off;
            if (d < 50 && i >= 0 && j >= 0 && i < m && j < m) if (const uint8_t *al = &A.p[(size_t)((j * m + i) * 3)]; *al > 0) {
                const float px = (float)i - ax, py = (float)j - ay; float gr[3], pc[3], pa[3]; tap(G, ax + flip * (px * co + py * so), ay - px * so + py * co, gr); const float qx = ax + .66f * (px * cs + py * sn), qy = ay - px * sn + py * cs; tap(P, qx, qy, pc); tap(Q, qx, qy, pa);
                const float a = (float)*al / 255 * (1 - hot::sm(48.5f, 49.6f, d)), pt = pa[0] / 255; const uint8_t *l = &L.p[(size_t)((j * m + i) * 3)]; int o[3]; for (int z = 0; z < 3; z++) o[z] = juce::jlimit(0, 255, juce::roundToInt(a * shade * ((float)l[z] * gr[z] / 100 * (1 - pt) + pc[z] * pt)));
                const int a8 = juce::roundToInt(255 * a); ((juce::PixelARGB *)bd.getPixelPointer(x, y))->setARGB((uint8_t)a8, (uint8_t)juce::jmin(a8, o[0]), (uint8_t)juce::jmin(a8, o[1]), (uint8_t)juce::jmin(a8, o[2])); }
            if (d > 24 && d < 61.5f) {
                const float at = (std::atan2(dx, -dy) * 57.29578f + 135) / 270, on = hot::sm(-.012f, .012f, v - at) * hot::sm(-.02f, 0, at), q = (d - 43.2f) / 1.9f, line = std::exp(-q * q), wide = std::exp(-std::abs(d - 43.2f) / 9) * .10f * (1 - hot::sm(48, 61, d)) * hot::sm(21, 42, d);
                const float s = on * (line * 1.5f + wide) + (1 - on) * line * .035f * (at > -.02f && at < 1.02f ? 1.0f : 0.0f); if (s < .003f) continue;
                const int R = (int)(255 * hot::tone(4.4f * s)), g = (int)(255 * hot::tone(.56f * s)), bl = (int)(255 * hot::tone(.03f * s)); ((juce::PixelARGB *)ed.getPixelPointer(x, y))->setARGB((uint8_t)R, (uint8_t)R, (uint8_t)juce::jmin(R, g), (uint8_t)juce::jmin(R, bl)); }
        }
    }
    /* traces of use: a few hair-thin scratches, each knob its own */
    { juce::Graphics g(b); const float s = 1 / u, c = SIDE * .5f * s, cap = 33.0f * s; juce::Random r(param * 7919 + 13); juce::Path round; round.addEllipse(c - cap, c - cap, 2 * cap, 2 * cap); g.reduceClipRegion(round); g.addTransform(juce::AffineTransform::rotation(turn, c, c));
      for (int i = 2 + r.nextInt(5); i > 0; i--) { const float a = r.nextFloat() * 6.28f, q = cap * 0.9f * r.nextFloat(), x = c + q * std::cos(a), y = c + q * std::sin(a), w = r.nextFloat() * 6.28f, l = cap * (0.15f + 0.5f * r.nextFloat()); g.setColour((r.nextInt(3) ? Colour(0xffffc890) : juce::Colours::black).withAlpha(0.05f + 0.10f * r.nextFloat())); g.drawLine(x, y, x + l * std::cos(w), y + l * std::sin(w), 0.55f * s); } }
    body = pics::finished(b); ember = pics::finished(e);
}
void Control::paint(juce::Graphics &g)
{
    auto *pr = panel.proc.param(param); const float n = pr->getValue(); if (std::abs(n - drawn) > 1e-5f || madeFor != panel.knobSize) make(n);
    const float over = isMouseOverOrDragging() ? 1.0f : .93f, f = panel.flicker > 0 ? .93f + .07f * std::sin(panel.flicker * (6.1f + (float)index * .37f) + (float)index * 2.1f) : 1.0f;
    if (body.isValid()) { exact(g, body, {}, SIDE, 1); exact(g, ember, {}, SIDE, juce::jmin(1.0f, over * f)); }
    if (panel.proc.midiLearn.isLearning(pr->getParameterIndex())) { g.setColour(INK); g.drawEllipse(SIDE * .5f - 53, SIDE * .5f - 52, 106, 106, 2.5f); }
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

Coal::Coal(Panel &p, int pr, juce::Rectangle<int> area) : param(pr), panel(p) { setBounds(area); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(shownAs(pr, 1)); }
bool Coal::on() const { return panel.proc.value(param) > .5f; }
void Coal::paint(juce::Graphics &g)
{
    const auto c = juce::Point<float>(15, (float)getHeight() * .5f); if (isMouseOver()) { g.setColour(AMBER.withAlpha(.55f)); g.drawEllipse(c.x - 10, c.y - 10, 20, 20, 1.2f); }
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { g.setColour(INK); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2), 6, 2); }
}
void Coal::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param); if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(on() ? 0.0f : 1.0f); panel.say(juce::String(DEF[param].name) + "   " + shownAs(param, panel.proc.value(param)));
}

/* ---- the desert. There are two pictures: everything dark, and everything alight. Each light is cut out of the second one and laid over the first, as strong as it burns. */
/* which holes stand open for a note: from the far end upwards, register by register */
void Desert::holes(int ney, int key, bool o[6])
{
    static constexpr int OPEN[13] = { 0, 1, 1, 2, 3, 3, 4, 5, 5, 6, 6, 6, 0 }; const int h = juce::jmax(0, key - ww::alive::BOTTOM[ney]), up = h < 13 ? h : h < 20 ? h - 12 : (h - 19) % 12;
    for (int i = 0; i < 6; i++) o[i] = key >= 0 && i >= 6 - OPEN[up]; if (key >= 0 && OPEN[up] == 0) o[5] = false;
}
void Desert::load()
{
    mask = pics::unpack(pics::load("who_png")); for (int i = 0; i < 3; i++) {
        int x0 = mask.w, y0 = mask.h, x1 = 0, y1 = 0; for (int y = 0; y < mask.h; y++) for (int x = 0; x < mask.w; x++) if (mask.p[(size_t)((y * mask.w + x) * 3 + i)] > 3) { x0 = juce::jmin(x0, x); x1 = juce::jmax(x1, x + 1); y0 = juce::jmin(y0, y); y1 = juce::jmax(y1, y + 1); }
        at[i] = { x0, y0, x1 - x0, y1 - y0 }; auto s = pics::blank(at[i].getWidth(), at[i].getHeight()); { const juce::Image::BitmapData b(s, juce::Image::BitmapData::writeOnly); for (int y = 0; y < s.getHeight(); y++) for (int x = 0; x < s.getWidth(); x++) ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB((uint8_t)(mask.p[(size_t)(((y + y0) * mask.w + x + x0) * 3 + i)]), 0, 0, 0); }
        shadow[i] = pics::finished(s); }
}
void Desert::fit(const pics::Rgb &a, const pics::Rgb &b, const pics::Rgb &clay)
{
    const float s = (float)a.w / 1500.0f; px = s; std::vector<juce::Image> made((size_t)(2 * LAMPS));
    auto axis = [](int i, float x) { const float *X = HOLE_X[i], *Y = HOLE_Y[i]; return Y[0] + (Y[5] - Y[0]) * (x - X[0]) / (X[5] - X[0]); };
    pics::each(LAMPS, [&](int l) {
        juce::Rectangle<float> r; const int ney = l / 6, k = l % 6, st = l - STONES;
        if (l < STONES) { const float x0 = k ? HOLE_X[ney][k - 1] : HOLE_X[ney][0] - 100, x1 = k < 5 ? HOLE_X[ney][k + 1] : HOLE_X[ney][5] + 100; r = { x0, HOLE_Y[ney][k] - 88, x1 - x0, 176 }; } else if (l < COALS) r = juce::Rectangle<float>(100, 100).withCentre({ stoneX(st), stoneY(st) }); else r = juce::Rectangle<float>(52, 52).withCentre({ COAL_X[l - COALS], COAL_Y });
        const auto q = r.transformedBy(juce::AffineTransform::scale(s)).getSmallestIntegerContainer().getIntersection({ 0, 0, a.w, a.h }); auto im = pics::blank(q.getWidth(), q.getHeight()), im2 = pics::blank(q.getWidth(), q.getHeight()); lamp[l].box = q.toFloat() / s;
        const juce::Image::BitmapData o(im, juce::Image::BitmapData::writeOnly), o2(im2, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < q.getHeight(); y++) for (int x = 0; x < q.getWidth(); x++) {
            const size_t i = (size_t)(((y + q.getY()) * a.w + x + q.getX()) * 3); const uint8_t *A = &a.p[i], *B = &b.p[i]; const int d[3] = { juce::jmax(0, B[0] - A[0]), juce::jmax(0, B[1] - A[1]), juce::jmax(0, B[2] - A[2]) }; const int most = juce::jmax(d[0], d[1], d[2]); if (most < 4) continue;
            const float X = ((float)(x + q.getX()) + .5f) / s, Y = ((float)(y + q.getY()) + .5f) / s; float w = 1;
            if (l < STONES) { const float c = HOLE_X[ney][k], n = X < c ? r.getX() : r.getRight(); w = 1 - hot::sm(0, 1, std::abs(X - c) / std::abs(n - c)); const float h = axis(ney, X); if (ney > 0 && Y < (h + axis(ney - 1, X)) * .5f) continue; if (ney < 2 && Y > (h + axis(ney + 1, X)) * .5f) continue; }
            else if (l < COALS) { const float e = (Y + 3.5f - DY) / SQUASH, f = X - DX; if (std::hypot(e, f) < RSTONE - 48) continue; float turn = std::atan2(f, -e) / juce::MathConstants<float>::twoPi * 24 - (float)st; turn -= 24 * std::round(turn / 24); w = 1 - hot::sm(0, 1, std::abs(turn)); }
            const float on = hot::sm(4, 34, (float)most) * w, g = l < STONES ? (float)clay.p[(size_t)((juce::jmin(clay.h - 1, (int)Y) * clay.w + juce::jmin(clay.w - 1, (int)X)) * 3 + 1)] / 255 : 0;      /* on wood the picture itself, on the ground (where the sand travels) only its light */
            const float al = (255 * on * (1 - g) + (float)most * w * g); int c[3]; for (int z = 0; z < 3; z++) c[z] = (int)((float)B[z] * on * (1 - g) + (float)d[z] * w * g); const int A8 = juce::jlimit(0, 255, juce::roundToInt(al));
            ((juce::PixelARGB *)o.getPixelPointer(x, y))->setARGB((uint8_t)A8, (uint8_t)juce::jmin(A8, c[0]), (uint8_t)juce::jmin(A8, c[1]), (uint8_t)juce::jmin(A8, c[2]));
            for (int z = 1; z < 3; z++) c[z] = (int)(((float)A[z] + (float)d[z] * (z == 1 ? .36f : .06f)) * on * (1 - g) + (float)d[z] * (z == 1 ? .36f : .06f) * w * g); ((juce::PixelARGB *)o2.getPixelPointer(x, y))->setARGB((uint8_t)A8, (uint8_t)juce::jmin(A8, c[0]), (uint8_t)juce::jmin(A8, c[1]), (uint8_t)juce::jmin(A8, c[2])); }      /* the same, barely glowing: red */
        made[(size_t)(2 * l)] = im; made[(size_t)(2 * l + 1)] = im2; });
    for (int i = 0; i < LAMPS; i++) { lamp[i].fire = pics::finished(made[(size_t)(2 * i)]); lamp[i].ember = pics::finished(made[(size_t)(2 * i + 1)]); }
}
/* embers first glow red, then burn yellow */
void Desert::Lamp::draw(juce::Graphics &g, float v) const
{
    if (v < .004f || !fire.isValid()) return;
    if (v < .98f) exact(g, ember, box.getPosition(), box.getWidth(), hot::sm(-.1f, .55f, v)); if (v > .3f) exact(g, fire, box.getPosition(), box.getWidth(), hot::sm(.3f, .98f, v));
}
int Desert::who(juce::Point<int> p) const
{
    if (mask.w == 0 || !juce::Rectangle<int>(mask.w, mask.h).contains(p)) return -1;
    for (int i = 0; i < 3; i++) if (mask.p[(size_t)((p.y * mask.w + p.x) * 3 + i)] > 127) return i;
    return -1;
}
Desert::Place Desert::onDisc(juce::Point<int> p, int *root)
{
    const float x = (float)p.x - DX, y = (float)p.y - DY, r = std::hypot(x, y); if (r < RGLASS + 12) return GLASS; if (r > RSTONE + 22 || r < RNAME - 18) return NOWHERE;
    if (root != nullptr) *root = (juce::roundToInt(std::atan2(x, -y) / juce::MathConstants<float>::twoPi * 12) + 12) % 12;
    return RING;
}
void Desert::set(int pr, int v) { auto *p = panel.proc.param(pr); const float to = p->convertTo0to1((float)v); if (std::abs(to - p->getValue()) > 1e-6f) { swtd::gestureTouch(this, p); p->setValueNotifyingHost(to); } panel.say(juce::String(DEF[pr].name) + "   " + shownAs(pr, (float)v)); }
void Desert::mouseMove(const juce::MouseEvent &e)
{
    int root = 0; const auto at = onDisc(e.getPosition(), &root); const int h = at == NOWHERE ? who(e.getPosition()) : at == GLASS ? 100 : 200 + root; if (h == hover) return;
    hover = h; setMouseCursor(h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    if (h >= 200) panel.say(juce::String("ROOT   ") + noteName(root), 900); else if (h == 100) panel.say("MAQAM   " + shownAs(MAQAM, panel.proc.value(MAQAM)), 900); else if (h >= 0) panel.say(instName(h), 900);
}
void Desert::mouseExit(const juce::MouseEvent &) { hover = -1; }
void Desert::menu()
{
    juce::PopupMenu m; const int now = juce::roundToInt(panel.proc.value(MAQAM)); for (int i = 0; i < maqam::NSCALES; i++) m.addItem(1 + i, maqam::SCALES[i].name, true, i == now);
    juce::Component::SafePointer<Desert> me(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(juce::Rectangle<int>(120, 60).withCentre({ (int)DX, (int)DY }))), [me](int r) { if (me != nullptr && r > 0) me->set(MAQAM, r - 1); });
}
void Desert::mouseDown(const juce::MouseEvent &e)
{
    int root = 0; const auto at = onDisc(e.getPosition(), &root);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(at == GLASS ? MAQAM : at == RING ? ROOT : INST)); return; }
    if (at == GLASS) menu(); else if (at == RING) set(ROOT, root); else if (const int i = who(e.getPosition()); i >= 0) panel.choose(i);
}
void Desert::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &w)
{
    const auto at = onDisc(e.getPosition()); if (at == NOWHERE) return; const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    const int pr = at == GLASS ? MAQAM : ROOT, n = pr == MAQAM ? maqam::NSCALES : 12; set(pr, ((juce::roundToInt(panel.proc.value(pr)) + (s > 0 ? 1 : -1)) % n + n) % n);
}
void Desert::light(int i, float to, float dt, float up, float down)
{
    auto &l = lamp[i]; l.v += (to - l.v) * juce::jmin(1.0f, dt * (to > l.v ? up : down)); if (std::abs(l.v - to) < 0.004f) l.v = to;
    if (std::abs(l.v - l.shown) > 0.008f || (l.v == to && l.shown != to)) { l.shown = l.v; repaint(l.box.getSmallestIntegerContainer().expanded(1)); if (i >= COALS) panel.repaint(l.box.getSmallestIntegerContainer().expanded(1)); }
}
void Desert::step(float dt)
{
    const int inst = juce::roundToInt(panel.proc.value(INST)); const bool all = panel.proc.value(SPLIT) > .5f;      /* SPLIT: all three lie in the sun */
    for (int i = 0; i < 3; i++) {      /* the ney that is played lies in the sun, its holes glimmer; the other two in the shade */
        const float br = panel.proc.breathOf(i), to = i == inst || all ? 0.0f : i == hover ? 0.08f : 0.26f; dim[i] = dim[i] < 0 ? to : dim[i] + (to - dim[i]) * juce::jmin(1.0f, dt * 7); if (std::abs(dim[i] - to) < 0.003f) dim[i] = to; if (std::abs(dim[i] - dimShown[i]) > 0.006f || (dim[i] == to && dimShown[i] != to)) { dimShown[i] = dim[i]; repaint(at[i]); }
        bool open[6]; holes(i, panel.proc.fingered(i), open); bool shut = panel.proc.fingered(i) >= 0; for (bool o : open) shut = shut && !o;      /* all holes covered, the lowest tones: they glow dark red under the fingers, so every tone shows */
        for (int k = 0; k < 6; k++) light(i * 6 + k, (open[k] || shut) && br > 0.004f ? (shut ? 0.42f : juce::jmin(1.0f, 0.34f + 0.85f * br)) * juce::jmin(1.0f, br * 12) : i == inst || all ? 0.12f : 0.0f, dt, 24, 7); }
    const auto &sc = maqam::SCALES[juce::roundToInt(panel.proc.value(MAQAM))]; const int root = juce::roundToInt(panel.proc.value(ROOT)); const bool on = panel.proc.value(SCALE) > .5f; const uint32_t now = panel.proc.sounding(); uint32_t in = 0;
    for (float c : sc.c) in |= 1u << (((juce::roundToInt(((float)root * 100 + sc.root + c) / 50)) % 24 + 24) % 24);
    for (int i = 0; i < 24; i++) light(STONES + i, (now >> i & 1) ? 1.0f : (in >> i & 1) ? (on ? (i == 2 * root ? 0.66f : 0.42f) : 0.14f) : 0.0f, dt, 22, 6);
    for (int i = 0; i < 4; i++) light(COALS + i, panel.coals[i]->on() ? 1.0f : 0.0f, dt, 16, 16);
    const int d = root + 16 * juce::roundToInt(panel.proc.value(MAQAM)) + (on ? 4096 : 0) + (panel.proc.value(WHITE) > .5f ? 8192 : 0); if (d != seenDisc) { seenDisc = d; repaint(juce::Rectangle<float>(170, 170).withCentre({ DX, DY }).getSmallestIntegerContainer()); }
}
void Desert::paint(juce::Graphics &g)
{
    const auto clip = g.getClipBounds(); g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality);
    for (int i = 0; i < 3; i++) if (dimShown[i] > 0.004f && clip.intersects(at[i])) { g.setOpacity(dimShown[i]); g.drawImage(shadow[i], at[i].toFloat()); }
    for (int i = 0; i < COALS; i++) if (auto &l = lamp[i]; l.shown > 0.004f && clip.toFloat().intersects(l.box)) l.draw(g, juce::jmin(1.0f, l.shown * (panel.flicker <= 0 ? 1 : .94f + .06f * std::sin(panel.flicker * 9 + (float)i))));
    if (!clip.toFloat().intersects(juce::Rectangle<float>(170, 170).withCentre({ DX, DY }))) return;
    const int root = juce::roundToInt(panel.proc.value(ROOT)); const bool on = panel.proc.value(SCALE) > .5f; const float ink = on ? 1.0f : 0.42f; auto put = [&](const juce::String &t, float y, float h, float level, float k) { panel.hotText(g, t, juce::Rectangle<float>(118, 34).withCentre({ DX, y }), h, k, level); };
    put(noteName(root), DY - 27, 34, ink, 0); put(maqam::SCALES[juce::roundToInt(panel.proc.value(MAQAM))].name, DY + 5, 25, ink, 0.06f); put(on ? (panel.proc.value(WHITE) > .5f ? "WHITE KEYS" : "SCALE ON") : "SCALE OFF", DY + 33, 14.5f, on ? 0.85f : 0.55f, 0.06f);
}

/* ---- the wind */
Air::Air() : juce::Thread("WUESTENWIND air") { setInterceptsMouseClicks(false, false); setAccessible(false); }
Air::~Air() { signalThreadShouldExit(); notify(); stopThread(3000); }
void Air::load()
{
    pics::Rgb a[6]; const char *names[6] = { "land1_png", "land2_png", "land3_png", "clay_png", "air_jpg", "fine_jpg" }; for (int i = 0; i < 6; i++) { a[i] = pics::unpack(pics::load(names[i])); if (threadShouldExit()) return; }
    const size_t n = (size_t)(hot::Wind::W * hot::Wind::H), m = (size_t)(hot::Wind::FW * hot::Wind::FH); for (auto *v : { &w.zs, &w.gx, &w.gy, &w.sun, &w.sky, &w.plate, &w.vig }) v->resize(n); for (auto *v : { &w.zc, &w.ground, &w.free_, &w.light, &w.fine }) v->resize(m);
    for (size_t i = 0; i < n; i++) { const uint8_t *x = &a[0].p[3 * i], *y = &a[1].p[3 * i], *z = &a[2].p[3 * i]; w.zs[i] = (float)(x[0] * 256 + x[1]) / 65535 * 2 - .8f; w.plate[i] = (float)x[2] / 255 * 2 - .8f; w.sun[i] = (float)y[0] / 255 * 1.1f; w.sky[i] = (float)y[1] / 255 * 1.3f; w.vig[i] = (float)y[2] / 255; w.gx[i] = ((float)z[0] / 255 - .5f) * 3; w.gy[i] = ((float)z[1] / 255 - .5f) * 3; }
    for (size_t i = 0; i < m; i++) { const uint8_t *x = &a[3].p[3 * i]; w.zc[i] = x[0]; w.ground[i] = x[1]; w.free_[i] = x[2]; w.light[i] = a[4].p[3 * i]; w.fine[i] = a[5].p[3 * i]; }
    w.start(); sandSoft = pics::blank(hot::Wind::FW, hot::Wind::BOT - hot::Wind::TOP); veilSoft = pics::blank(hot::Wind::FW, hot::Wind::FH);
}
void Air::work()
{
    auto copy = [](juce::Image &im, const std::vector<uint32_t> &p) { const juce::Image::BitmapData b(im, juce::Image::BitmapData::writeOnly); for (int y = 0; y < im.getHeight(); y++) std::memcpy(b.getLinePointer(y), &p[(size_t)(y * im.getWidth())], (size_t)im.getWidth() * 4); };
    const double a = juce::Time::getMillisecondCounterHiRes(); w.step(juce::jlimit(0.0f, 0.1f, due), to); w.makeVeil(); copy(veilSoft, w.veil); const double b = juce::Time::getMillisecondCounterHiRes(); cost += b - a;
    newSand = turn++ % 2 == 0; if (newSand) { w.makeSand(); copy(sandSoft, w.sand); costSand += juce::Time::getMillisecondCounterHiRes() - b; } ++frames;
}
void Air::run()
{
    load(); if (threadShouldExit()) return;
    w.makeSand(); work(); state = DONE;
    while (!threadShouldExit()) { wait(-1); if (threadShouldExit()) return; if (state == ASKED) { work(); state = DONE; } }
}
void Air::take() { veil = pics::finished(veilSoft); if (newSand) { sand = pics::finished(sandSoft); any = true; } grainsShown = (int)w.g.size(); }
/* breath is wind. Without it a breeze goes on for a while, then the air stands still and nothing is worked out any more, until somebody plays or moves the mouse. */
void Air::tick(float dt, float breath, bool looked)
{
    clock += dt; due += dt; if (breath > .02f) calm = 8; else if (looked) calm = juce::jmax(calm, 6.0f); else calm = juce::jmax(0.0f, calm - dt); if (any) greet = juce::jmax(0.0f, greet - dt); if (any && born < 1) born = juce::jmin(1.0f, born + dt * 3);
    const float want = breath > .02f ? .28f + .50f * juce::jmin(1.0f, breath) + .08f * (float)std::sin(clock * 2.1) + .06f * (float)std::sin(clock * 5.3) : greet > 0 ? .55f : calm > 0 ? .10f + .05f * (float)std::sin(clock * 1.3) : 0.0f;
    if (still) { if (state == NOTYET) { load(); w.makeSand(); state = FREE; } to = want; work(); due = 0; take(); return; }
    if (!isShowing() && !unseen) return;
    if (state == NOTYET && !isThreadRunning()) { startThread(juce::Thread::Priority::low); return; }
    if (state == DONE) { take(); state = FREE; getParentComponent()->repaint(); }
    if (state == FREE && due > juce::jlimit(.038f, .4f, pace) && (want > 0 || awake() || grainsShown > 0)) { to = want; if (calm <= 0 && w.gust < .008f) w.gust = 0; state = ASKED; notify(); due = 0; }
}
void Air::drawSand(juce::Graphics &g) { if (!sand.isValid()) return; g.setOpacity(born); g.setImageResamplingQuality(SMOOTH); g.drawImage(sand, juce::Rectangle<float>(0, hot::Wind::TOP, hot::Wind::FW, hot::Wind::BOT - hot::Wind::TOP)); }
void Air::paint(juce::Graphics &g) { if (!veil.isValid() || grainsShown + (w.gust > .004f) == 0) return; g.setOpacity(1); g.setImageResamplingQuality(SMOOTH); g.drawImage(veil, getLocalBounds().toFloat());
    if (g.getClipBounds().getHeight() > hot::Wind::FH / 2) pace += (.0025f * (float)(juce::Time::getMillisecondCounterHiRes() - began) - pace) * .2f; }      /* never more than four tenths of the window's time: a slow computer gets fewer pictures */

Panel::Panel(WuestenwindProcessor &p) : proc(p), window(*this)
{
    setSize(W, H); setOpaque(true);
    { const auto m = pics::data("KufamMedium_ttf"); face = juce::Typeface::createSystemTypefaceFor(m.getData(), m.getSize()); }
    window.load(); window.setBounds(0, 0, W, 690); addAndMakeVisible(window);
    auto coal = [&](int pr, juce::Rectangle<int> r) { addAndMakeVisible(coals.add(new Coal(*this, pr, r))); }; coal(SCALE, { 720, 19, 88, 30 }); coal(WHITE, { 816, 19, 144, 30 }); coal(SPLIT, { 968, 19, 86, 30 }); coal(MPE, { 1061, 19, 70, 30 });
    for (int i = 0; i < 11; i++) { auto *c = controls.add(new Control(*this, i, rowK[i])); c->setBounds(juce::roundToInt(KNOB_X[i]) - Control::SIDE / 2, (int)KNOB_Y - Control::SIDE / 2, Control::SIDE, Control::SIDE); addAndMakeVisible(c); }
    air.setBounds(0, 0, W, H); addAndMakeVisible(air);
    help.withZoom().withManual(kManual, juce::String::fromUTF8("W\xc3\x9cSTENWIND")); help.setBounds(316, 20, 28, 28); addAndMakeVisible(help); kofi.setBounds(352, 20, 28, 28); addAndMakeVisible(kofi);
    entry.setBounds(NAME.reduced(2, 4)); entry.setFont(font(21)); entry.setJustification(juce::Justification::centred); entry.setInputRestrictions(24); entry.setSelectAllWhenFocused(true); entry.setTextToShowWhenEmpty("NAME", AMBER.withAlpha(0.4f));
    entry.setColour(juce::TextEditor::backgroundColourId, Colour(0xff1a0c05)); entry.setColour(juce::TextEditor::outlineColourId, AMBER.withAlpha(0.5f)); entry.setColour(juce::TextEditor::focusedOutlineColourId, AMBER); entry.setColour(juce::TextEditor::textColourId, INK); entry.setColour(juce::TextEditor::highlightColourId, AMBER.withAlpha(0.35f)); entry.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    entry.onReturnKey = [this] { done(true); }; entry.onEscapeKey = [this] { done(false); }; addChildComponent(entry);
    startTimerHz(60);
}
/* the board in three parts: a click on the knobs' names brings them near */
std::vector<szoom::Section> Panel::sections()
{
    std::vector<szoom::Section> v; for (auto q : { std::pair<int, int> { 0, 4 }, { 5, 7 }, { 8, 10 } }) { const float x = KNOB_X[q.first] - 60, w = KNOB_X[q.second] - KNOB_X[q.first] + 120; v.push_back({ { x, 676, w, 172 }, { x + 4, 697, w - 8, 24 } }); }
    return v;
}
void Panel::fit(double s)
{
    if (std::abs(s - px) < 1e-4) return;
    px = s; auto at = [s](double v) { return juce::jmax(1, juce::roundToInt(v * s)); }; pics::Rgb still, lit, clay; const int w = at(W), h = at(H); knobSize = at(Control::SIDE); const int body = knobSize - 2 * juce::roundToInt((Control::SIDE - 108) * .5 * s);
    pics::each(3, [&](int i) { if (i == 0) still = pics::sized("panel_jpg", w, h); else if (i == 1) lit = pics::sized("lit_jpg", w, h); else {
        clay = pics::unpack(pics::load("clay_png")); grain = pics::sized("grain_png", body, body);
        auto split = [&](const char *name, pics::Rgb &c, pics::Rgb &a) { const auto im = pics::load(name); const juce::Image::BitmapData b(im, juce::Image::BitmapData::readOnly); pics::Rgb o; o.w = im.getWidth(); o.h = im.getHeight(); o.p.resize((size_t)(o.w * o.h * 3)); auto m = o; for (int y = 0; y < o.h; y++) for (int x = 0; x < o.w; x++) { const auto q = b.getPixelColour(x, y); uint8_t *p = &o.p[(size_t)((y * o.w + x) * 3)], *z = &m.p[(size_t)((y * o.w + x) * 3)]; p[0] = q.getRed(); p[1] = q.getGreen(); p[2] = q.getBlue(); z[0] = z[1] = z[2] = q.getAlpha(); }
            c.w = c.h = a.w = a.h = body; c.p.resize((size_t)(body * body * 3)); a.p.resize(c.p.size()); pics::scale(o.p.data(), o.w, o.h, o.w * 3, c.p.data(), body, body, 3); pics::scale(m.p.data(), o.w, o.h, o.w * 3, a.p.data(), body, body, 3); };
        split("knob_png", knobLight, knobAlpha); split("pointer_png", pointer, pointerAlpha); } });
    window.fit(still, lit, clay); back = pics::finished(pics::image(still)); repaint();
}
void Panel::hotText(juce::Graphics &g, const juce::String &t, juce::Rectangle<float> r, float h, float kern, float level) const
{
    auto f = font(h, kern); const float w = juce::GlyphArrangement::getStringWidth(f, t); if (w > r.getWidth()) f = f.withHeight(juce::jmax(11.0f, h * r.getWidth() / w)); g.setFont(f);
    /* its glow: the writing twice out of focus, kept until it says something else */
    const float k = juce::jlimit(.5f, 1.5f, (float)px * .5f), rim = 16; const juce::String key = t + "/" + juce::String(f.getHeight(), 1) + "/" + juce::String(k, 2); auto *at = &glows[0]; for (auto &q : glows) { if (q.key == key) { at = &q; break; } if (q.used < at->used) at = &q; }
    if (at->key != key) {
        const int gw = juce::roundToInt((juce::jmin(w, r.getWidth()) + 2 * rim) * k), gh = juce::roundToInt((h + 2 * rim) * k); auto soft = pics::blank(gw, gh); { juce::Graphics q(soft); q.addTransform(juce::AffineTransform::scale(k)); q.setFont(f); q.setColour(juce::Colours::white); q.drawText(t, juce::Rectangle<float>(0, 0, (float)gw / k, (float)gh / k), juce::Justification::centred, false); }
        const size_t n = (size_t)(gw * gh); std::vector<float> a(n), sum(n); juce::Image::BitmapData b(soft, juce::Image::BitmapData::readWrite); for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) a[(size_t)(y * gw + x)] = (float)b.getPixelPointer(x, y)[juce::PixelARGB::indexA];
        auto blur = [&](float sigma) { std::vector<float> c((size_t)(2 * (int)(3 * sigma) + 1)), z(n); const int R = (int)c.size() / 2; float all = 0; for (int i = -R; i <= R; i++) all += c[(size_t)(i + R)] = std::exp(-.5f * (float)(i * i) / (sigma * sigma)); for (auto &v : c) v /= all;
            for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { float v = 0; for (int i = juce::jmax(-R, -x); i <= juce::jmin(R, gw - 1 - x); i++) v += c[(size_t)(i + R)] * a[(size_t)(y * gw + x + i)]; z[(size_t)(y * gw + x)] = v; }
            for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { float v = 0; for (int i = juce::jmax(-R, -y); i <= juce::jmin(R, gh - 1 - y); i++) v += c[(size_t)(i + R)] * z[(size_t)((y + i) * gw + x)]; sum[(size_t)(y * gw + x)] += v * (sigma < 3 * k ? .75f : 1.05f); } }; blur(1.7f * k); blur(5.0f * k);
        for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { const int v = (int)juce::jmin(255.0f, sum[(size_t)(y * gw + x)]); ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB((uint8_t)v, (uint8_t)v, (uint8_t)(v * 84 / 255), (uint8_t)(v * 6 / 255)); }
        at->key = key; at->im = pics::finished(soft); }
    at->used = ++glowClock; g.setOpacity(level); g.drawImage(at->im, juce::Rectangle<float>((float)at->im.getWidth() / k, (float)at->im.getHeight() / k).withCentre(r.getCentre()));
    g.setColour(INK.interpolatedWith(Colour(0xfffff4c0), .25f).withAlpha(level)); g.drawText(t, r, juce::Justification::centred, false);
}
void Panel::paint(juce::Graphics &g)
{
    air.began = juce::Time::getMillisecondCounterHiRes();
    if (back.isValid()) exact(g, back, {}, W, 1); else g.fillAll(Colour(0xff2a1408));
    g.setOpacity(1); air.drawSand(g);
    for (int i = 0; i < 4; i++) { auto &l = window.lamp[Desert::COALS + i]; l.draw(g, l.shown); }
    if (!g.getClipBounds().intersects(DISPLAY)) return;
    hotText(g, shown >= 0 ? juce::String(DEF[shown].name) + "   " + shownAs(shown, proc.value(shown)) : note.isNotEmpty() ? note : soundName(), NAME.toFloat().reduced(4, 0), 24, 0.06f, 1);
    auto arrow = [&](juce::Rectangle<int> b, float d) { const auto c = b.getCentre().toFloat(); juce::Path p; p.addTriangle(c.x - d * 5, c.y - 7, c.x - d * 5, c.y + 7, c.x + d * 7, c.y); g.setColour(Colour(0xffff5205).withAlpha(.042f)); for (float w = 1.5f; w < 17; w += 1.5f) g.strokePath(p, juce::PathStrokeType(w, juce::PathStrokeType::curved)); g.setColour(INK); g.fillPath(p); };
    arrow(PREV, -1); arrow(NEXT, 1); hotText(g, entry.isVisible() ? "OK" : "SAVE", SAVE.toFloat(), 15.5f, 0.05f, .95f);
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
/* the two helpers are burnt into the board like the writing */
void Help::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1.5f); const bool over = isMouseOver(); if (over) { g.setColour(AMBER.withAlpha(.35f)); g.fillEllipse(c); }
    g.setColour(BURNT.withAlpha(.92f)); g.drawEllipse(c.reduced(.8f), 1.9f); if (auto *p = dynamic_cast<Panel *>(getParentComponent())) g.setFont(p->font(20)); g.drawText("?", c.translated(0, .6f), juce::Justification::centred);
}
void Cup::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1.5f); if (isMouseOver()) { g.setColour(AMBER.withAlpha(.35f)); g.fillEllipse(c); } g.setColour(BURNT.withAlpha(.92f)); g.drawEllipse(c.reduced(.8f), 1.9f);
    const float w = c.getWidth() * .54f, h = w * 14 / 16; const auto b = c.withSizeKeepingCentre(w, h).translated(.6f, .6f); const auto tf = juce::AffineTransform::scale(w / 16, h / 14).translated(b.getX(), b.getY()); juce::Path cup, handle;
    cup.startNewSubPath(1.2f, 3.6f); cup.lineTo(11.8f, 3.6f); cup.lineTo(11.8f, 8.0f); cup.quadraticTo(11.8f, 12.2f, 8.0f, 12.2f); cup.lineTo(5.0f, 12.2f); cup.quadraticTo(1.2f, 12.2f, 1.2f, 8.0f); cup.closeSubPath(); cup.addRoundedRectangle(0.4f, 2.4f, 12.2f, 1.5f, 0.75f);
    handle.startNewSubPath(12, 4.8f); handle.lineTo(13.2f, 4.8f); handle.quadraticTo(15.0f, 4.8f, 15.0f, 6.4f); handle.quadraticTo(15.0f, 8.1f, 13.2f, 8.1f); handle.lineTo(12, 8.1f); g.fillPath(cup, tf); g.strokePath(handle, juce::PathStrokeType(1.7f * w / 16), tf);
}
void Panel::tick(float dt)
{
    clock += dt; const auto m = getMouseXYRelative(); const bool looked = m != mouse && getLocalBounds().contains(m); mouse = m; float breath = 0; for (int i = 0; i < 3; i++) breath = juce::jmax(breath, proc.breathOf(i));
    const bool playing = breath > .02f; flicker = playing ? 1.0f + (float)std::fmod(clock, 1000.0) : 0; window.step(dt); air.tick(dt, breath, looked);
    for (auto *c : controls) { auto *p = proc.param(c->param); if (std::abs(p->getValue() - c->drawn) > 1e-5f) { c->repaint(); if (c->param == shown) repaint(DISPLAY); } else if (proc.midiLearn.isLearning(p->getParameterIndex())) c->repaint(); }
    if (note.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > noteEnd) { note = {}; repaint(DISPLAY); }
    if (seen != soundName()) { seen = soundName(); repaint(DISPLAY); }
}
void Panel::timerCallback() { const double now = juce::Time::getMillisecondCounterHiRes(); const float dt = last > 0 ? (float)juce::jlimit(0.001, 0.05, (now - last) * 0.001) : 0.016f; last = now; tick(dt); }

WuestenwindEditor::WuestenwindEditor(WuestenwindProcessor &p) : AudioProcessorEditor(p), panel(p), zoom(*this, panel, Panel::W, Panel::H, INK, BURNT), proc(p)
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
        else if (auto *b = dynamic_cast<ww_ui::Coal *>(&c)) f.label = DEF[b->param].name;
        else if (&c == &panel.window) f.label = Desert::onDisc(at) != Desert::NOWHERE ? "THE DISC" : "THE NEYS";
        else if (&c == &panel) f.label = panel.at(at);
        return f; });
    values = std::make_unique<swtd::ValueEntry>(this, *tips);
    welcome::firstRun("WUESTENWIND", false);
    if (welcome::pending("WUESTENWIND")) {
        welcome::Card::Info i; i.plugin = "WUESTENWIND"; i.title = juce::String::fromUTF8("W\xc3\x9cSTENWIND"); i.signature = { "CARAVAN", "NIGHT DUNES", "DEEP WELL" }; i.glow = AMBER;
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
