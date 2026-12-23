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

/* the layout is that of tools/design/front.py */
namespace {
const Colour AMBER(0xffffb347), INK(0xffffd691);      /* one light for everything that shines: embers */
constexpr int YK = 818, FRAMES = 96, KNOB = 140;
constexpr int rowK[10] = { SLIDE, AIR, LIFE, INHALE, VIB, RATE, WARM, ROOM, SIZE, VOL };
int col(int i) { return juce::roundToInt(50 + 1400.0 / 12 * (i + 0.5)); }
const juce::Rectangle<int> WINDOW(50, 44, 1400, 576), DISPLAY(1139, 641, 302, 32), PREV(1139, 641, 34, 32), NEXT(1407, 641, 34, 32), SAVE(1357, 641, 50, 32), NAME(1173, 641, 184, 32);
/* a square picture made for the screen's pixels, put exactly on them (while the window is being resized it only stretches) */
void exact(juce::Graphics &g, const juce::Image &im, const juce::Component &c)
{
    const float s = g.getInternalContext().getPhysicalPixelScaleFactor(), unit = (float)c.getWidth(); g.setOpacity(1.0f);
    auto snap = [s](int v) { const float at = (float)v * s; return (std::round(at) - at) / s; };
    if (std::abs((float)im.getWidth() - unit * s) < 1.0f) g.drawImageTransformed(im, juce::AffineTransform::scale(1.0f / s).translated(snap(c.getX()), snap(c.getY())));
    else g.drawImageTransformed(im, juce::AffineTransform::scale(unit / (float)im.getWidth()));
}
}

Control::Control(Panel &p, int pr) : param(pr), panel(p), shade(0.95f + 0.10f * (float)((pr * 37 + 11) % 26) / 25.0f) { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setTitle(DEF[pr].name); }
bool Control::hitTest(int x, int y) { const float c = (float)getWidth() * 0.5f - 7.0f; return juce::Point<float>((float)x, (float)y).getDistanceFrom({ c, c }) < 45.0f; }
/* traces of use, each knob its own: hair-thin scratches and a dull thumb mark on the cap, turning with it; dust in the grip */
void Control::wear(int size)
{
    juce::Graphics g(made); const float s = (float)size / KNOB, c = (float)size * 0.5f - 7 * s, cap = 34.0f * s; juce::Random r(param * 7919 + 13); const float turn = juce::degreesToRadians(drawn * 270.0f - 135.0f);
    { juce::Graphics::ScopedSaveState keep(g); juce::Path round; round.addEllipse(c - cap, c - cap, 2 * cap, 2 * cap); g.reduceClipRegion(round); g.addTransform(juce::AffineTransform::rotation(turn, c, c));
      const float a = r.nextFloat() * 6.28f, d = cap * (0.25f + 0.4f * r.nextFloat()), mx = c + d * std::cos(a), my = c + d * std::sin(a), m = cap * (0.45f + 0.35f * r.nextFloat());
      g.setGradientFill(juce::ColourGradient(Colour(0xff8a7a66).withAlpha(0.05f + 0.07f * r.nextFloat()), mx, my, Colour(0x008a7a66), mx + m, my, true)); g.fillEllipse(mx - m, my - m, 2 * m, 2 * m);
      for (int i = 3 + r.nextInt(5); i > 0; i--) { const float b = r.nextFloat() * 6.28f, e = cap * 0.9f * r.nextFloat(), x = c + e * std::cos(b), y = c + e * std::sin(b), w = r.nextFloat() * 6.28f, l = cap * (0.15f + 0.5f * r.nextFloat()); g.setColour((r.nextInt(3) ? juce::Colours::white : juce::Colours::black).withAlpha(0.05f + 0.10f * r.nextFloat())); g.drawLine(x, y, x + l * std::cos(w), y + l * std::sin(w), 0.55f * s); } }
    for (int i = 4 + r.nextInt(7); i > 0; i--) { const float b = r.nextFloat() * 6.28f + turn, e = (37.0f + 5 * r.nextFloat()) * s, q = (0.35f + 0.4f * r.nextFloat()) * s; g.setColour(Colour(0xffb8ab98).withAlpha(0.16f + 0.2f * r.nextFloat())); g.fillEllipse(c + e * std::cos(b) - q, c + e * std::sin(b) - q, 2 * q, 2 * q); }
}
void Control::paint(juce::Graphics &g)
{
    auto *pr = panel.proc.param(param); const float n = pr->getValue();
    if (!panel.knob.empty()) {
        if (!made.isValid() || std::abs(n - drawn) > 1e-5f || madeFor != panel.knobSize) {      /* between two pictures of the turn: both, by their share */
            drawn = n; madeFor = panel.knobSize; const float p = n * (FRAMES - 1); const int a = juce::jlimit(0, FRAMES - 2, (int)p); const int m = juce::roundToInt((p - (float)a) * 256), u = juce::roundToInt(shade * 256);
            const auto &A = panel.knob[(size_t)a], &B = panel.knob[(size_t)a + 1];
            made = juce::Image(juce::Image::ARGB, madeFor, madeFor, false, juce::SoftwareImageType());
            { juce::Image::BitmapData o(made, juce::Image::BitmapData::writeOnly), x(A, juce::Image::BitmapData::readOnly), y(B, juce::Image::BitmapData::readOnly);
            for (int r = 0; r < madeFor; r++) { auto *d = o.getLinePointer(r); auto *s = x.getLinePointer(r); auto *t = y.getLinePointer(r);
                for (int c = 0; c < madeFor * 4; c += 4) { const int al = t[c + juce::PixelARGB::indexA]; for (int k = 0; k < 4; k++) { const int v = (s[c + k] * (256 - m) + t[c + k] * m) >> 8; d[c + k] = (uint8_t)(k == juce::PixelARGB::indexA ? v : juce::jmin(al, v * u >> 8)); } } } }
            wear(madeFor);
        }
        exact(g, made, *this);
    }
    if (panel.proc.midiLearn.isLearning(pr->getParameterIndex())) { const float c = (float)getWidth() * 0.5f - 7; g.setColour(AMBER); g.drawEllipse(c - 49, c - 49, 98, 98, 2.5f); }
}
void Control::mouseEnter(const juce::MouseEvent &) { panel.show(param); }
void Control::mouseExit(const juce::MouseEvent &) { if (!open) panel.show(-1); }
void Control::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    if (e.mods.isCommandDown()) return;      /* (typing a value: swtd::ValueEntry) */
    start = p->getValue(); open = true; swtd::gestureBegin(p); panel.show(param);
}
void Control::mouseDrag(const juce::MouseEvent &e)
{
    if (!open) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, start - (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1100.0f : 240.0f));
    if (std::abs(v - p->getValue()) > 1e-6f) p->setValueNotifyingHost(v);
}
void Control::mouseUp(const juce::MouseEvent &) { if (!open) return; open = false; swtd::gestureEnd(panel.proc.param(param)); if (!isMouseOver()) panel.show(-1); }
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


Pearl::Pearl(Panel &p, int pr, int v, juce::Point<int> at, juce::Rectangle<int> area) : param(pr), value(v), panel(p), centre(at) { setBounds(area); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(shownAs(pr, (float)v)); }
bool Pearl::on() const { return juce::roundToInt(panel.proc.value(param)) == value; }
void Pearl::tick(float dt) { const float to = on() ? 1.0f : 0.0f; glow = glow < 0 ? to : glow + (to - glow) * juce::jmin(1.0f, dt * 16); if (std::abs(glow - to) < 0.01f) glow = to; if (std::abs(glow - shown) > 0.004f || panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) repaint(); }
void Pearl::paint(juce::Graphics &g)
{
    shown = glow; const auto c = (centre - getPosition()).toFloat(); const float k = juce::jmax(0.0f, glow);
    auto disc = [&](float r, juce::ColourGradient q) { g.setGradientFill(q); g.fillEllipse(c.x - r, c.y - r, 2 * r, 2 * r); };
    if (k < 1) { g.setColour(Colour(0xff1c0f06).withAlpha(0.46f * (1 - k))); g.fillEllipse(c.x - 14.2f, c.y - 14.2f, 28.4f, 28.4f); }       /* unlit: the pearl rests in its own shade */
    if (k > 0) {
        juce::ColourGradient halo(AMBER.withAlpha(0.40f * k), c.x, c.y, AMBER.withAlpha(0.0f), c.x + 30, c.y, true); halo.addColour(0.50, AMBER.withAlpha(0.30f * k)); halo.addColour(0.74, AMBER.withAlpha(0.08f * k)); disc(30, halo);
        juce::ColourGradient in(Colour(0xfffff6da).withAlpha(0.96f * k), c.x, c.y, Colour(0xffe79a24).withAlpha(0.80f * k), c.x + 14.4f, c.y, true); in.addColour(0.45, Colour(0xffffe08a).withAlpha(0.92f * k)); disc(14.4f, in); }
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { g.setColour(AMBER); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2), 6, 2); }
}
void Pearl::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param); if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    const float to = p->convertTo0to1((float)(isSwitch(param) ? (on() ? 0 : 1) : value)); if (std::abs(to - p->getValue()) > 1e-6f) { swtd::gestureTouch(this, p); p->setValueNotifyingHost(to); }
    panel.say(juce::String(DEF[param].name) + "   " + shownAs(param, panel.proc.value(param)));
}

/* ---- the desert.  two pictures: the evening, and the light that comes out of the holes; every hole takes its share of the second */
namespace { constexpr float DX = DISC[0], DY = DISC[1], RSTONE = DISC[3], RNAME = DISC[4], RGLASS = DISC[5]; }
/* which holes stand open for a note: from the far end upwards, register by register */
void Desert::holes(int ney, int key, bool o[6])
{
    static constexpr int OPEN[13] = { 0, 1, 1, 2, 3, 3, 4, 5, 5, 6, 6, 6, 0 }; const int h = juce::jmax(0, key - ww::alive::BOTTOM[ney]), up = h < 13 ? h : h < 20 ? h - 12 : (h - 19) % 12;
    for (int i = 0; i < 6; i++) o[i] = key >= 0 && i >= 6 - OPEN[up]; if (key >= 0 && OPEN[up] == 0) o[5] = false;
}
void Desert::fit(int wd, int h)
{
    pics::each(3, [&](int i) { (i == 0 ? dark : i == 1 ? shine : mask) = pics::sized(i == 0 ? "desert_jpg" : i == 1 ? "glow_jpg" : "who_png", wd, h); });
    const float s = (float)wd / 1400.0f; for (auto &r : row) { r.x0 = wd; r.y0 = h; r.x1 = r.y1 = 0; }
    for (int y = 0; y < h; y++) for (int x = 0; x < wd; x++) for (int i = 0; i < 3; i++) if (mask.p[(size_t)((y * wd + x) * 3 + i)] > 3) { auto &r = row[i]; r.x0 = juce::jmin(r.x0, x); r.x1 = juce::jmax(r.x1, x + 1); r.y0 = juce::jmin(r.y0, y); r.y1 = juce::jmax(r.y1, y + 1); }
    for (int i = 0; i < 3; i++) row[i].shine = juce::Rectangle<float>(HOLE_X[i][0] - 120, HOLE_Y[i][2] - 70, HOLE_X[i][5] - HOLE_X[i][0] + 240, 140).transformedBy(juce::AffineTransform::scale(s)).getSmallestIntegerContainer();
    out = juce::Image(juce::Image::RGB, wd, h, false, juce::SoftwareImageType()); draw({ 0, 0, wd, h }); repaint();
}
int Desert::who(juce::Point<int> p) const
{
    if (!out.isValid() || !getLocalBounds().contains(p)) return -1;
    const int x = p.x * out.getWidth() / getWidth(), y = p.y * out.getHeight() / getHeight(); for (int i = 0; i < 3; i++) if (mask.p[(size_t)((y * out.getWidth() + x) * 3 + i)] > 127) return i;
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
/* the breath leaves the open holes and the end of the tube and takes the sand along; without it the grains fall */
void Desert::blow(float dt, int ney, float breath)
{
    auto box = [](const Grain &g) { return juce::Rectangle<float>(g.x - 16, g.y - 8, 24, 16); };
    for (auto &g : grains) {
        repaint(box(g).getSmallestIntegerContainer()); g.t += dt; const float push = 70 + 330 * breath * g.size;
        g.vx += (push - g.vx) * juce::jmin(1.0f, dt * 2.2f); g.vy += ((22 * std::sin(g.t * 5 + g.wob) + 34 * std::sin(g.t * 1.3f + 2 * g.wob)) * (0.3f + breath) - g.vy) * juce::jmin(1.0f, dt * 3);
        g.x += g.vx * dt; g.y += g.vy * dt; repaint(box(g).getSmallestIntegerContainer()); }
    grains.erase(std::remove_if(grains.begin(), grains.end(), [](const Grain &g) { return g.t > g.life || g.x > 1420 || g.y > 590 || g.y < -14; }), grains.end());
    if (ney < 0 || breath < 0.02f) { due = 0; return; }
    due += dt * (20 + 130 * breath * breath);
    while (due > 1) { due -= 1; if (grains.size() >= 130) continue;
        Grain g; g.size = 0.45f + 0.55f * rnd.nextFloat(); g.wob = 6.28f * rnd.nextFloat(); g.t = 0; g.life = 0.8f + 1.8f * rnd.nextFloat(); const int k = rnd.nextInt(9); const bool hole = k < 6 && row[ney].key[k] > 0.25f;
        if (hole) { const float side = rnd.nextBool() ? 1.0f : -1.0f; g.x = HOLE_X[ney][k] + 8 * (rnd.nextFloat() - 0.5f); g.y = HOLE_Y[ney][k] + side * RAD[ney] * (0.6f + 0.5f * rnd.nextFloat()); g.vx = 60 + 90 * breath; g.vy = side * (40 + 90 * rnd.nextFloat()) * breath; }
        else { g.x = END_X[ney] + 6 + 14 * rnd.nextFloat(); g.y = END_Y[ney] + RAD[ney] * 1.6f * (rnd.nextFloat() - 0.5f); g.vx = 160 + 330 * breath * rnd.nextFloat(); g.vy = 60 * (rnd.nextFloat() - 0.5f); }
        grains.push_back(g); }
}
void Desert::step(float dt)
{
    if (!out.isValid()) return;
    const int inst = juce::roundToInt(panel.proc.value(INST)), wd = out.getWidth(); const float s = (float)getWidth() / (float)wd; int blown = -1; float all = 0; juce::RectangleList<int> dirty;
    for (int i = 0; i < 3; i++) {
        auto &r = row[i]; const float br = panel.proc.breathOf(i); if (br > all) { all = br; blown = i; }
        const float to = i == inst ? 1.0f : i == hover ? 0.84f : 0.58f; r.light = first || r.light < 0 ? to : r.light + (to - r.light) * juce::jmin(1.0f, dt * 7); if (std::abs(r.light - to) < 0.003f) r.light = to;
        if (std::abs(r.light - r.dlight) > 0.006f || (r.light == to && r.light != r.dlight)) { r.dlight = r.light; dirty.add({ r.x0, r.y0, r.x1 - r.x0, r.y1 - r.y0 }); }
        bool open[6]; holes(i, panel.proc.fingered(i), open); bool moved = false;
        for (int k = 0; k < 6; k++) { const float goal = open[k] ? juce::jmin(1.0f, 0.30f + 0.85f * br) * juce::jmin(1.0f, br * 12) : 0.0f; float &v = r.key[k]; v += (goal - v) * juce::jmin(1.0f, dt * (goal > v ? 24.0f : 9.0f)); if (v < 0.004f && goal == 0) v = 0; if (std::abs(v - r.dkey[k]) > 0.010f || (v == 0 && r.dkey[k] != 0)) { moved = true; r.dkey[k] = v; } }
        if (moved) dirty.add(r.shine);
    }
    first = false; for (auto &q : dirty) if (!q.isEmpty()) { draw(q); repaint((q.toFloat() * s).getSmallestIntegerContainer().expanded(1)); }
    /* the stones */
    const auto &sc = maqam::SCALES[juce::roundToInt(panel.proc.value(MAQAM))]; const int root = juce::roundToInt(panel.proc.value(ROOT)); const bool on = panel.proc.value(SCALE) > .5f; const uint32_t now = panel.proc.sounding(); uint32_t in = 0;
    for (float c : sc.c) in |= 1u << (((juce::roundToInt(((float)root * 100 + sc.root + c) / 50)) % 24 + 24) % 24);
    for (int i = 0; i < 24; i++) { const float to = (now >> i & 1) ? 1.0f : (in >> i & 1) ? (on ? 0.52f : 0.13f) : 0.0f; gem[i] += (to - gem[i]) * juce::jmin(1.0f, dt * (to > gem[i] ? 22.0f : 6.0f)); if (std::abs(gem[i] - to) < 0.004f) gem[i] = to;
        if (std::abs(gem[i] - dgem[i]) > 0.008f || (gem[i] == to && dgem[i] != to)) { dgem[i] = gem[i]; const float a = (float)i * juce::MathConstants<float>::twoPi / 24; repaint(juce::Rectangle<float>(72, 72).withCentre({ DX + RSTONE * std::sin(a), DY - RSTONE * std::cos(a) }).getSmallestIntegerContainer()); } }
    const int d = root + 16 * juce::roundToInt(panel.proc.value(MAQAM)) + (on ? 4096 : 0) + (panel.proc.value(WHITE) > .5f ? 8192 : 0); if (d != seenDisc) { seenDisc = d; repaint(juce::Rectangle<float>(400, 400).withCentre({ DX, DY }).getSmallestIntegerContainer()); }
    if (!grains.empty() || all > 0.02f) blow(dt, blown, juce::jmin(1.0f, all));
}
void Desert::draw(juce::Rectangle<int> q)
{
    const int wd = out.getWidth(), ht = out.getHeight(); q = q.getIntersection(out.getBounds()); if (q.isEmpty()) return;
    const float s = (float)wd / 1400.0f; int light[3]; for (int i = 0; i < 3; i++) light[i] = juce::roundToInt(256 * juce::jmax(0.0f, row[i].dlight));
    std::vector<int> lit((size_t)(3 * q.getWidth()));      /* for every column: how much of its light each ney shows there */
    for (int i = 0; i < 3; i++) for (int x = 0; x < q.getWidth(); x++) { const float u = (float)(x + q.getX()) / s; const auto &h = HOLE_X[i]; float v; if (u <= h[0]) v = row[i].dkey[0]; else if (u >= h[5]) v = row[i].dkey[5]; else { int k = 0; while (u > h[k + 1]) k++; const float t = (u - h[k]) / (h[k + 1] - h[k]), z = t * t * (3 - 2 * t); v = row[i].dkey[k] * (1 - z) + row[i].dkey[k + 1] * z; } lit[(size_t)(i * q.getWidth() + x)] = juce::roundToInt(256 * v); }
    const int b0 = juce::roundToInt((HOLE_Y[0][2] + HOLE_Y[1][2]) * 0.5f * s), b1 = juce::roundToInt((HOLE_Y[1][2] + HOLE_Y[2][2]) * 0.5f * s); juce::ignoreUnused(ht);
    juce::Image::BitmapData o(out, q.getX(), q.getY(), q.getWidth(), q.getHeight(), juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < q.getHeight(); y++) {
        const int Y = y + q.getY(), zone = Y < b0 ? 0 : Y < b1 ? 1 : 2; const size_t at = (size_t)((Y * wd + q.getX()) * 3); const uint8_t *c = &dark.p[at], *g = &shine.p[at], *m = &mask.p[at]; uint8_t *d = o.getLinePointer(y); const int *a = &lit[(size_t)(zone * q.getWidth())];
        for (int x = 0; x < q.getWidth(); x++, c += 3, g += 3, m += 3, d += o.pixelStride) {
            const int L = 256 - ((m[0] * (256 - light[0]) + m[1] * (256 - light[1]) + m[2] * (256 - light[2])) >> 8), G = a[x];
            auto one = [&](int k) { const int v = juce::jmin(255, c[k] * L >> 8), w = g[k] * G >> 8; return (uint8_t)(255 - (255 - v) * (255 - w) / 255); };
            d[juce::PixelRGB::indexR] = one(0); d[juce::PixelRGB::indexG] = one(1); d[juce::PixelRGB::indexB] = one(2); } }
}
void Desert::paint(juce::Graphics &g)
{
    if (!out.isValid()) { g.fillAll(Colour(0xff2a170c)); return; }
    g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); g.drawImage(out, getLocalBounds().toFloat()); const auto clip = g.getClipBounds().toFloat();
    auto disc = [&](float x, float y, float r, const juce::ColourGradient &q) { g.setGradientFill(q); g.fillEllipse(x - r, y - r, 2 * r, 2 * r); };
    /* the embers in the open holes */
    for (int i = 0; i < 3; i++) for (int k = 0; k < 6; k++) if (const float v = row[i].dkey[k]; v > 0.01f) {
        const float x = HOLE_X[i][k], y = HOLE_Y[i][k], r = RAD[i] * 0.335f, R = r * 3.4f; if (!clip.intersects(juce::Rectangle<float>(x - R, y - R, 2 * R, 2 * R))) continue;
        juce::ColourGradient in(Colour(0xfffff3cf).withAlpha(juce::jmin(1.0f, v * 1.15f)), x + r * .15f, y + r * .1f, Colour(0xffe8661a).withAlpha(0.92f * juce::jmin(1.0f, v * 1.3f)), x + r * 1.05f, y, true); in.addColour(0.5, Colour(0xffffc15a).withAlpha(juce::jmin(1.0f, v * 1.2f))); disc(x, y, r, in);
        juce::ColourGradient halo(AMBER.withAlpha(0.42f * v), x, y, AMBER.withAlpha(0.0f), x + R, y, true); halo.addColour(0.32, AMBER.withAlpha(0.27f * v)); halo.addColour(0.62, AMBER.withAlpha(0.07f * v)); disc(x, y, R, halo); }
    /* the disc: its stones, the root, the glass */
    if (clip.intersects(juce::Rectangle<float>(400, 400).withCentre({ DX, DY }))) {
        const int root = juce::roundToInt(panel.proc.value(ROOT)); const bool on = panel.proc.value(SCALE) > .5f;
        for (int i = 0; i < 24; i++) { const float a = (float)i * juce::MathConstants<float>::twoPi / 24, x = DX + RSTONE * std::sin(a), y = DY - RSTONE * std::cos(a), r = i % 2 ? 4.9f : 8.6f, v = dgem[i];
            if (v > 0.01f) { juce::ColourGradient in(Colour(0xfffff0c8).withAlpha(juce::jmin(1.0f, 1.25f * v)), x, y, Colour(0xffe06a14).withAlpha(juce::jmin(1.0f, 1.2f * v)), x + r, y, true); in.addColour(0.5, AMBER.withAlpha(juce::jmin(1.0f, 1.25f * v))); disc(x, y, r, in);
                const float R = r * 1.6f + 17 * v; juce::ColourGradient halo(AMBER.withAlpha(0.55f * v), x, y, AMBER.withAlpha(0.0f), x + R, y, true); halo.addColour(0.4, AMBER.withAlpha(0.26f * v)); halo.addColour(0.72, AMBER.withAlpha(0.06f * v)); disc(x, y, R, halo); }
            if (i == 2 * root) { g.setColour(AMBER.withAlpha(on ? 0.95f : 0.45f)); g.drawEllipse(x - 14.5f, y - 14.5f, 29, 29, 1.6f); } }
        const float R = RGLASS - 3; juce::ColourGradient bed(Colour(0xff1d1208), DX, DY, Colour(0xff070403), DX, DY + R, true); disc(DX, DY, R, bed);
        const juce::String name = maqam::SCALES[juce::roundToInt(panel.proc.value(MAQAM))].name; const float ink = on ? 1.0f : 0.42f;
        auto put = [&](const juce::String &t, float y, float h, float a, float k) { auto f = juce::Font(juce::FontOptions(panel.face)).withHeight(h).withExtraKerningFactor(k); const float w = juce::GlyphArrangement::getStringWidth(f, t); if (w > 98) f = f.withHeight(h * 98 / w); g.setFont(f); const juce::Rectangle<float> b(DX - 58, y - 16, 116, 32);
            if (on) for (int i = 0; i < 8; i++) { const float q = (float)i * juce::MathConstants<float>::pi / 4; g.setColour(AMBER.withAlpha(0.05f)); g.drawText(t, b.translated(2.2f * std::cos(q), 2.2f * std::sin(q)), juce::Justification::centred, false); } g.setColour(INK.withAlpha(a)); g.drawText(t, b, juce::Justification::centred, false); };
        put(noteName(root), DY - 27, 25, ink, 0); put(name, DY + 1, 23, ink, 0.05f); put(on ? (panel.proc.value(WHITE) > .5f ? "WHITE KEYS" : "SCALE ON") : "SCALE OFF", DY + 27, 12.5f, on ? 0.8f : 0.5f, 0.08f);
        { juce::Graphics::ScopedSaveState keep(g); juce::Path c; c.addEllipse(DX - R, DY - R, 2 * R, 2 * R); g.reduceClipRegion(c); g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.13f), DX - 34, DY - 44, juce::Colours::transparentWhite, DX + 6, DY + 4, true)); g.fillEllipse(DX - 74, DY - 80, 92, 82); }
    }
    if (grains.empty()) return;
    juce::Graphics::ScopedSaveState keep(g); juce::Path edge; edge.addRoundedRectangle(getLocalBounds().toFloat().reduced(3), 11); g.reduceClipRegion(edge);
    for (auto &p : grains) { if (!clip.intersects(juce::Rectangle<float>(p.x - 16, p.y - 8, 24, 16))) continue; const float k = juce::jmin(1.0f, p.t * 8) * juce::jmin(1.0f, (p.life - p.t) * 2.2f); if (k <= 0) continue; const float r = 0.55f + 0.75f * p.size * p.size, l = r + 0.0055f * std::abs(p.vx) * p.size; g.setColour(juce::Colours::black.withAlpha(0.24f * k)); g.fillEllipse(p.x + 3 - l, p.y + 5 - r, 2 * l, 2 * r); g.setColour(Colour(0xffffd9a0).withAlpha((0.35f + 0.5f * p.size) * k)); g.fillEllipse(p.x - l, p.y - r, 2 * l, 2 * r); }
}

Panel::Panel(WuestenwindProcessor &p) : proc(p), window(*this)
{
    setSize(W, H); setOpaque(true);
    { const auto m = pics::data("BarlowSemiBold_ttf"); face = juce::Typeface::createSystemTypefaceFor(m.getData(), m.getSize()); }
    window.setBounds(WINDOW); addAndMakeVisible(window);
    auto pearl = [&](int pr, int v, juce::Point<int> at, juce::Rectangle<int> r) { addAndMakeVisible(pearls.add(new Pearl(*this, pr, v, at, r))); };
    pearl(MODE, 0, { col(0) - 28, 790 }, { 50, 763, 98, 54 }); pearl(MODE, 1, { col(0) - 28, 846 }, { 50, 819, 98, 54 }); pearl(MPE, 1, { col(11), YK }, { col(11) - 40, 778, 80, 80 });
    pearl(SCALE, 1, { 372, 657 }, { 340, 637, 112, 57 }); pearl(WHITE, 1, { 1070, 657 }, { 952, 637, 150, 57 });
    for (int i = 0; i < 10; i++) { auto *c = controls.add(new Control(*this, rowK[i])); c->setBounds(col(i + 1) + 7 - KNOB / 2, YK + 7 - KNOB / 2, KNOB, KNOB); addAndMakeVisible(c); }
    help.withManual(kManual, juce::String::fromUTF8("W\xc3\x9cSTENWIND")); help.setBounds(244, 643, 28, 28); addAndMakeVisible(help); kofi.setBounds(280, 643, 28, 28); addAndMakeVisible(kofi);
    tag = pics::load("swtdr34mztag_png");
    entry.setBounds(NAME.reduced(2, 2)); entry.setFont(juce::Font(juce::FontOptions(face)).withHeight(20)); entry.setJustification(juce::Justification::centred); entry.setInputRestrictions(24); entry.setSelectAllWhenFocused(true); entry.setTextToShowWhenEmpty("NAME", AMBER.withAlpha(0.4f));
    entry.setColour(juce::TextEditor::backgroundColourId, Colour(0xff17130a)); entry.setColour(juce::TextEditor::outlineColourId, AMBER.withAlpha(0.5f)); entry.setColour(juce::TextEditor::focusedOutlineColourId, AMBER); entry.setColour(juce::TextEditor::textColourId, INK); entry.setColour(juce::TextEditor::highlightColourId, AMBER.withAlpha(0.35f)); entry.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    entry.onReturnKey = [this] { done(true); }; entry.onEscapeKey = [this] { done(false); }; addChildComponent(entry);
    startTimerHz(60);
}
void Panel::fit(double s)
{
    if (std::abs(s - px) < 1e-4) return;
    px = s; auto at = [s](int v) { return juce::jmax(1, juce::roundToInt(v * s)); };
    window.fit(at(WINDOW.getWidth()), at(WINDOW.getHeight())); back = pics::image(pics::sized("panel_jpg", at(W), at(H)));
    knobSize = at(KNOB); knob.clear(); for (int i = 0; i < FRAMES; i++) knob.emplace_back(juce::Image::ARGB, knobSize, knobSize, true, juce::SoftwareImageType());
    const auto sheet = pics::unpack(pics::load("knobs_jpg")), mask = pics::unpack(pics::load("knobs_alpha_png")); const int q = mask.w;
    auto make = [&](const std::vector<uint8_t> &src, int from, juce::Image &to) {      /* RGBA, premultiplied, scaled */
        std::vector<uint8_t> r((size_t)(to.getWidth() * to.getHeight() * 4)); pics::scale(src.data(), from, from, from * 4, r.data(), to.getWidth(), to.getHeight(), 4);
        juce::Image::BitmapData b(to, juce::Image::BitmapData::writeOnly); const uint8_t *c = r.data();
        for (int y = 0; y < to.getHeight(); y++) for (int x = 0; x < to.getWidth(); x++, c += 4) ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB(c[3], juce::jmin(c[0], c[3]), juce::jmin(c[1], c[3]), juce::jmin(c[2], c[3]));
    };
    pics::each(FRAMES, [&](int i) {
        std::vector<uint8_t> t((size_t)(q * q * 4)); const int ox = i % 12 * q, oy = i / 12 * q;
        for (int y = 0; y < q; y++) for (int x = 0; x < q; x++) { const uint8_t *c = &sheet.p[(size_t)(((oy + y) * sheet.w + ox + x) * 3)]; uint8_t *o = &t[(size_t)((y * q + x) * 4)]; const int a = mask.p[(size_t)((y * q + x) * 3)]; for (int k = 0; k < 3; k++) o[k] = (uint8_t)(c[k] * a / 255); o[3] = (uint8_t)a; }
        make(t, q, knob[(size_t)i]);
    });
    repaint();
}
void Panel::paint(juce::Graphics &g)
{
    if (back.isValid()) g.drawImage(back, getLocalBounds().toFloat()); else g.fillAll(Colour(0xff0b0a0a));
    { const juce::Rectangle<float> m(71, 641, 242, 32); g.setGradientFill(juce::ColourGradient(Colour(0xff131211), m.getCentreX(), m.getCentreY(), Colour(0xff080808), m.getX(), m.getY(), true)); g.fillRoundedRectangle(m, 4); }
    if (tag.isValid()) { g.setOpacity(0.86f); g.drawImage(tag, juce::Rectangle<float>(80, 645, 156, 24), juce::RectanglePlacement::centred); g.setOpacity(1.0f); }
    const auto r = DISPLAY.toFloat(); g.setGradientFill(juce::ColourGradient(Colour(0xff151107), r.getCentreX(), r.getCentreY(), Colour(0xff080604), r.getX(), r.getY(), true)); g.fillRoundedRectangle(r, 4);
    const juce::String t = shown >= 0 ? juce::String(DEF[shown].name) + "   " + shownAs(shown, proc.value(shown)) : note.isNotEmpty() ? note : soundName();
    { auto f = juce::Font(juce::FontOptions(face)).withHeight(21).withExtraKerningFactor(0.06f); const float w = juce::GlyphArrangement::getStringWidth(f, t), room = (float)NAME.getWidth() - 8; if (w > room) f = f.withHeight(juce::jmax(12.0f, 21 * room / w)); g.setFont(f); }
    for (int i = 0; i < 8; i++) { const float a = (float)i * juce::MathConstants<float>::pi / 4; g.setColour(AMBER.withAlpha(0.055f)); g.drawText(t, NAME.toFloat().translated(2.2f * std::cos(a), 2.2f * std::sin(a)), juce::Justification::centred, false); }
    g.setColour(INK); g.drawText(t, NAME, juce::Justification::centred, false);
    auto arrow = [&](juce::Rectangle<int> b, float d) { const auto c = b.getCentre().toFloat(); juce::Path p; p.addTriangle(c.x - d * 4, c.y - 7, c.x - d * 4, c.y + 7, c.x + d * 7, c.y); g.setColour(AMBER.withAlpha(0.9f)); g.fillPath(p); };
    arrow(PREV, -1); arrow(NEXT, 1);
    g.setColour(AMBER.withAlpha(0.8f)); g.setFont(juce::Font(juce::FontOptions(face)).withHeight(14).withExtraKerningFactor(0.06f)); g.drawText(entry.isVisible() ? "OK" : "SAVE", SAVE, juce::Justification::centred, false); g.drawRoundedRectangle(SAVE.toFloat().withSizeKeepingCentre(46, 20), 4, 1.0f);
    { juce::Graphics::ScopedSaveState s(g); juce::Path c; c.addRoundedRectangle(r, 4); g.reduceClipRegion(c); g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.10f), r.getX() + 60, r.getY(), juce::Colours::transparentWhite, r.getX() + 90, r.getBottom() + 6, false)); g.fillRect(r); }
}
void Panel::show(int p) { shown = p; repaint(DISPLAY.expanded(2)); }
void Panel::say(const juce::String &t, double ms) { note = t; noteEnd = juce::Time::getMillisecondCounterHiRes() + ms; repaint(DISPLAY.expanded(2)); }
void Panel::choose(int i)
{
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
    const auto c = getLocalBounds().toFloat().reduced(1); const bool over = isMouseOver();
    g.setColour(Colour(0xff0b1012).withAlpha(over ? 1.0f : 0.85f)); g.fillEllipse(c); g.setColour(Colour(0xffffcf5c).withAlpha(over ? 1.0f : 0.8f)); g.drawEllipse(c.reduced(0.6f), 1.2f);
    g.setFont(juce::Font(juce::FontOptions(c.getWidth() * 0.68f, juce::Font::bold))); g.drawText("?", c.translated(0, -0.3f), juce::Justification::centred);
}
void Panel::tick(float dt)
{
    window.step(dt); for (auto *k : pearls) k->tick(dt);
    for (auto *c : controls) { auto *p = proc.param(c->param); if (std::abs(p->getValue() - c->drawn) > 1e-5f) { c->repaint(); if (c->param == shown) repaint(DISPLAY); } else if (proc.midiLearn.isLearning(p->getParameterIndex())) c->repaint(); }
    if (note.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > noteEnd) { note = {}; repaint(DISPLAY); }
    if (seen != soundName()) { seen = soundName(); repaint(DISPLAY); }
}
void Panel::timerCallback() { const double now = juce::Time::getMillisecondCounterHiRes(); const float dt = last > 0 ? (float)juce::jlimit(0.001, 0.05, (now - last) * 0.001) : 0.016f; last = now; tick(dt); }

WuestenwindEditor::WuestenwindEditor(WuestenwindProcessor &p) : AudioProcessorEditor(p), panel(p), proc(p)
{
    addAndMakeVisible(panel);
    setResizable(true, true); setResizeLimits(Panel::W * 2 / 5, Panel::H * 2 / 5, Panel::W * 2, Panel::H * 2); getConstrainer()->setFixedAspectRatio((double)Panel::W / Panel::H);
    const bool kept = proc.uiScale > 0.1; double s = kept ? proc.uiScale : winsize::last(0);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; const double part = s > 0.1 ? 0.92 : 0.70, most = juce::jmin(a.getWidth() * part / Panel::W, a.getHeight() * part / Panel::H); s = s > 0.1 ? juce::jmin(s, most) : juce::jmin(1.0, most); }
    if (s <= 0.1) s = 0.8;
    s = juce::jlimit(0.4, 2.0, s); setSize(juce::roundToInt(Panel::W * s), juce::roundToInt(Panel::H * s)); ready = true; sharp();
    tips = std::make_unique<swtd::Tips>(this, "wuestenwind", kTips);
    tips->setFinder([this](juce::Component &c, juce::Point<int> at) {
        swtd::Found f; if (auto *k = dynamic_cast<ww_ui::Control *>(&c)) { f.param = proc.param(k->param); f.label = DEF[k->param].name; }
        else if (auto *b = dynamic_cast<ww_ui::Pearl *>(&c)) f.label = isSwitch(b->param) ? juce::String(DEF[b->param].name) : shownAs(b->param, (float)b->value);
        else if (&c == &panel.window) f.label = Desert::onDisc(at) != Desert::NOWHERE ? "THE DISC" : "THE NEYS";
        else if (&c == &panel) f.label = panel.at(at);
        return f; });
    values = std::make_unique<swtd::ValueEntry>(this, *tips);
}
WuestenwindEditor::~WuestenwindEditor() { stopTimer(); if (proc.uiScale > 0.1) winsize::remember(proc.uiScale); }
double WuestenwindEditor::wanted() const
{
    double screen = 1; if (auto *d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) screen = d->scale;
    return juce::jlimit(0.3, 2.5, (double)getWidth() / Panel::W * screen * (double)juce::jmax(0.1f, juce::Component::getApproximateScaleFactorForComponent(this)));
}
void WuestenwindEditor::timerCallback() { panel.fit(wanted()); startTimer(700); }      /* also when the window moves to a screen with other pixels */
void WuestenwindEditor::resized()
{
    const float s = (float)getWidth() / (float)Panel::W; panel.setTransform(juce::AffineTransform::scale(s)); panel.setTopLeftPosition(0, 0);
    if (ready) { proc.uiScale = s; startTimer(160); }       /* while it is drawn larger the pictures only stretch */
}
