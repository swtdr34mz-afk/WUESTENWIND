/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WUESTENWIND) */
/* A ney, dry and close, on a tray of blackened metal with a star pattern, sand blown over it; a darkened sun is the disc of the scales, eleven knobs of old silver with a wreath of carnelian.
 * Everything is one rendered picture (tools/design/scene.py); light from within shows what sounds and what is set, and the player's breath is the wind that drives the sand (HotWind.h). */
#pragma once
#include "../common/SwtdPicture.h"
#include "PluginProcessor.h"
#include "Pictures.h"
#include "HotWind.h"
#include "SwtdKofi.h"
#include "SwtdHelp.h"
#include "SwtdGrip.h"
#include "SwtdWelcome.h"
#include "SectionZoom.h"

namespace ww_ui {
class Panel;
class Control : public juce::Component      /* a knob, and the wreath of stones around it, alight as far as it is turned */
{
public:
    Control(Panel &p, int index, int param);
    void paint(juce::Graphics &) override;
    bool hitTest(int, int) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    static constexpr int SIDE = 140; const int param; float drawn = -1;
private:
    void make(float value);
    Panel &panel; const int index; float start = 0, shade; bool open = false; swtd::Grip grip; juce::Image body; int madeFor = 0;
};
class Bead : public juce::Component         /* a switch: a stone, alight when it is on */
{
public:
    Bead(Panel &p, int param, juce::Rectangle<int> area);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseEnter(const juce::MouseEvent &) override { repaint(); }
    void mouseExit(const juce::MouseEvent &) override { repaint(); }
    bool on() const;
    const int param;
private:
    Panel &panel;
};
class Sky : public juce::Component       /* the ney and the sun: what is clicked, what is lit */
{
public:
    explicit Sky(Panel &p) : panel(p) {}
    void paint(juce::Graphics &) override;
    bool hitTest(int x, int y) override { return who({ x, y }) >= 0 || onDisc({ x, y }) != NOWHERE; }
    void mouseMove(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void step(float dt);
    void fit(const pics::Rgb &still, const pics::Rgb &lit);      /* cuts out every light, at the screen's pixels */
    static int who(juce::Point<int>);        /* the name burnt in there: 0 NEY, 1 LOW NEY, 2 BASS NEY, -1: none */
    enum Place { NOWHERE, GLASS, RING }; static Place onDisc(juce::Point<int>, int *root = nullptr);
    float glow(int hole) const { return lamp[HOLES + hole].v; }
    float stone(int i) const { return lamp[i].v; }
    float name(int i) const { return lamp[NAMES + i].v; }
    float sun() const { return heat; }
    static void holes(int ney, int key, bool open[6]);
    enum { BEADS = 24, HOLES = 28, NAMES = 34, LAMPS = 37 };      /* first the quarter tones around the sun, C = 0 */
    struct Lamp { juce::Image ember, light; juce::Rectangle<float> box; float v = 0, shown = 0; void draw(juce::Graphics &, float level) const; } lamp[LAMPS];
private:
    void menu();
    void set(int param, int v);
    void light(int i, float to, float dt, float up, float down);
    Panel &panel; juce::Image corona; float heat = 0, heatShown = 0; int hover = -1, seenDisc = -1;
};
class Air : public juce::Component, private juce::Thread      /* the wind: worked out beside the window's own thread, shown when a picture is ready */
{
public:
    Air(); ~Air() override;
    void paint(juce::Graphics &) override;
    void tick(float dt, float breath, bool looked);
    bool awake() const { return calm > 0 || w.gust > .008f; }
    int flying() const { return grainsShown; }
    bool still = false, unseen = false;     /* (tests: no thread, every tick is one picture; or the thread also without a window) */
    double cost = 0, began = 0; int frames = 0;
private:
    void run() override; void load(); void work(); void take();
    enum { NOTYET, FREE, ASKED, DONE }; std::atomic<int> state { NOTYET };
    hot::Wind w; juce::Image veilSoft, veil; float to = 0, due = 0, calm = 9, greet = 1.6f, pace = 0; double clock = 0; int grainsShown = 0; bool any = false;
};
class Breath : public swtd::BreathKey      /* what blows the ney: its name in the star of the floor, and a thread of light as long as the breath that comes in */
{
public:
    explicit Breath(Panel &);
private:
    void draw(juce::Graphics &, const juce::String &says, float level, bool over) override;
    Panel &panel;
};
class Help : public swtd::HelpButton { public: using swtd::HelpButton::HelpButton; void paint(juce::Graphics &) override; };
class Cup : public swtd::KofiButton { public: void paint(juce::Graphics &) override; };
class Panel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1500, H = 960;
    explicit Panel(WuestenwindProcessor &);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void step(int dir);
    void askName();
    juce::String at(juce::Point<int>) const;
    juce::String soundName() const { const auto u = proc.userName(); return u.isNotEmpty() ? u : proc.getProgramName(proc.program); }
    void fit(double scale);
    static std::vector<szoom::Section> sections();
    void show(int p); void say(const juce::String &t, double ms = 1300);
    void choose(int inst);
    void tick(float dt);
    juce::Font font(float h, float kern = 0) const { return juce::Font(juce::FontOptions(face)).withPointHeight(h).withExtraKerningFactor(kern); }
    void hotText(juce::Graphics &, const juce::String &, juce::Rectangle<float>, float height, float kern, float level) const;      /* writing that glows */
    void write(juce::Graphics &, const juce::String &, juce::Point<float> middle, float height, float kern, float most = 1e6f) const;      /* centred on its capitals */
    WuestenwindProcessor &proc;
    juce::OwnedArray<Control> controls; juce::OwnedArray<Bead> beads;
    Sky window; Air air;
    Breath blows;
    Cup kofi; Help help { "wuestenwind" };
    juce::Image back; pics::Rgb dark, lit, turns, pointer /* (this one with alpha: 4 bytes) */; double px = 0; int knobSize = 0; juce::Typeface::Ptr face;
private:
    void timerCallback() override;
    void menu(); void done(bool keep);
    struct Glow { juce::String key; juce::Image im; uint32_t used = 0; }; mutable Glow glows[14]; mutable uint32_t glowClock = 0;
    juce::TextEditor entry; int shown = -1; juce::String seen, note; double noteEnd = 0, last = 0; juce::Point<int> mouse; float lookedFor = 0; double clock = 0;
};
}
class WuestenwindEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit WuestenwindEditor(WuestenwindProcessor &);
    ~WuestenwindEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff0a0a0d)); }
    void resized() override;
    void sharp() { stopTimer(); nearBefore = 0; timerCallback(); }
    ww_ui::Panel panel;
    szoom::Driver zoom;                      /* (after the panel: gone before it) */
    juce::Component *welcomeCard() const { return card.get(); }
private:
    void timerCallback() override;
    std::unique_ptr<swtd::Tips> tips; std::unique_ptr<swtd::ValueEntry> values; std::unique_ptr<welcome::Card> card; double nearBefore = 0;
    double wanted() const;
    WuestenwindProcessor &proc; bool ready = false;
    swtd::SoftWindow softWindow { *this };      /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WuestenwindEditor)
};
