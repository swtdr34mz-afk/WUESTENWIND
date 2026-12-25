/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WUESTENWIND) */
/* The desert, close up and at noon: three neys of cane on cracked clay, a slice of dry wood with the tones of the scale, eleven knobs of wood in burnt holes.
 * Everything is one rendered picture (tools/design/heat.py); embers show what sounds and what is set, and the player's breath is the wind that drives the sand (HotWind.h). */
#pragma once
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
class Control : public juce::Component      /* a knob, and the embers in the gap around it */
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
    static constexpr int SIDE = 124; const int param; float drawn = -1;
private:
    void make(float value);
    Panel &panel; const int index; float start = 0, shade; bool open = false; swtd::Grip grip; juce::Image body, ember; int madeFor = 0;
};
class Coal : public juce::Component         /* a switch: a hole burnt into the board, with a glowing coal in it when it is on */
{
public:
    Coal(Panel &p, int param, juce::Rectangle<int> area);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseEnter(const juce::MouseEvent &) override { repaint(); }
    void mouseExit(const juce::MouseEvent &) override { repaint(); }
    bool on() const;
    const int param;
private:
    Panel &panel;
};
class Desert : public juce::Component       /* the neys and the disc: what is clicked, what glows */
{
public:
    explicit Desert(Panel &p) : panel(p) {}
    void paint(juce::Graphics &) override;
    bool hitTest(int x, int y) override { return who({ x, y }) >= 0 || onDisc({ x, y }) != NOWHERE; }
    void mouseMove(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void step(float dt);
    void fit(const pics::Rgb &still, const pics::Rgb &lit, const pics::Rgb &clay);      /* cuts out every light, at the screen's pixels */
    void load();
    int who(juce::Point<int>) const;        /* the ney there, -1: none */
    enum Place { NOWHERE, GLASS, RING }; static Place onDisc(juce::Point<int>, int *root = nullptr);
    float glow(int ney, int hole) const { return lamp[ney * 6 + hole].v; }
    float stone(int i) const { return lamp[18 + i].v; }
    static void holes(int ney, int key, bool open[6]);
    enum { STONES = 18, COALS = 42, LAMPS = 45 };
    struct Lamp { juce::Image ember, fire; juce::Rectangle<float> box; float v = 0, shown = 0; void draw(juce::Graphics &, float level) const; } lamp[LAMPS];
private:
    void menu();
    void set(int param, int v);
    void light(int i, float to, float dt, float up, float down);
    Panel &panel; pics::Rgb mask; juce::Image shadow[3]; float dim[3] { -1, -1, -1 }, dimShown[3] { -1, -1, -1 }; juce::Rectangle<int> at[3]; int hover = -1, seenDisc = -1; double px = 1;
};
class Air : public juce::Component, private juce::Thread      /* the wind: worked out beside the window's own thread, shown when a picture is ready */
{
public:
    Air(); ~Air() override;
    void paint(juce::Graphics &) override;
    void tick(float dt, float breath, bool looked);
    void drawSand(juce::Graphics &);
    bool awake() const { return calm > 0 || w.gust > .008f; }
    int flying() const { return grainsShown; }
    bool still = false, unseen = false;     /* (tests: no thread, every tick is one picture; or the thread also without a window) */
    double cost = 0, costSand = 0, began = 0; int frames = 0;
private:
    void run() override; void load(); void work(); void take();
    enum { NOTYET, FREE, ASKED, DONE }; std::atomic<int> state { NOTYET };
    hot::Wind w; juce::Image sandSoft, veilSoft, sand, veil; float to = 0, due = 0, calm = 9, greet = 1.6f, born = 0, pace = 0; double clock = 0; int turn = 0, grainsShown = 0; bool newSand = false, any = false;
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
    juce::Font font(float h, float kern = 0) const { return juce::Font(juce::FontOptions(face)).withHeight(h).withExtraKerningFactor(kern); }
    void hotText(juce::Graphics &, const juce::String &, juce::Rectangle<float>, float height, float kern, float level) const;      /* writing that glows */
    WuestenwindProcessor &proc;
    juce::OwnedArray<Control> controls; juce::OwnedArray<Coal> coals;
    Desert window; Air air;
    Cup kofi; Help help { "wuestenwind" };
    juce::Image back; pics::Rgb knobLight, knobAlpha, grain, pointer, pointerAlpha; double px = 0; int knobSize = 0; float flicker = 1; juce::Typeface::Ptr face;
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
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff160a04)); }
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
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WuestenwindEditor)
};
