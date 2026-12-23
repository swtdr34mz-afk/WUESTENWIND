/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WUESTENWIND) */
/* The desert: three neys on wind-rippled sand whose open holes glow with the breath, sand that flies with it, and the disc
 * of the scales whose stones show the tones. All parts are rendered 3D models (tools/design), this code only lights and moves them. */
#pragma once
#include "PluginProcessor.h"
#include "Pictures.h"
#include "SwtdKofi.h"
#include "SwtdHelp.h"

namespace ww_ui {
class Panel;
class Control : public juce::Component      /* a knob */
{
public:
    Control(Panel &p, int param);
    void paint(juce::Graphics &) override;
    bool hitTest(int, int) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    const int param; float drawn = -1;
private:
    void wear(int size);
    Panel &panel; float start = 0; bool open = false; const float shade; juce::Image made; int madeFor = 0;
};
class Pearl : public juce::Component        /* a button of mother of pearl, lit from within */
{
public:
    Pearl(Panel &p, int param, int value, juce::Point<int> at, juce::Rectangle<int> area);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    bool on() const; void tick(float dt);
    const int param, value;
private:
    Panel &panel; const juce::Point<int> centre; float glow = -1, shown = -1;
};
class Desert : public juce::Component       /* the window: the neys, the light in their holes, the sand, the disc */
{
public:
    explicit Desert(Panel &p) : panel(p) { setOpaque(true); }
    void paint(juce::Graphics &) override;
    void mouseMove(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void step(float dt);
    void fit(int w, int h);
    int who(juce::Point<int>) const;        /* the ney there, -1: none */
    enum Place { NOWHERE, GLASS, RING }; static Place onDisc(juce::Point<int>, int *root = nullptr);
    float glow(int ney, int hole) const { return row[ney].key[hole]; }
    float stone(int i) const { return gem[i]; }
    int flying() const { return (int)grains.size(); }
    static void holes(int ney, int key, bool open[6]);
private:
    struct Row { float light = -1, dlight = -1, key[6] {}, dkey[6] {}; int x0 = 0, y0 = 0, x1 = 0, y1 = 0; juce::Rectangle<int> shine; };
    struct Grain { float x, y, vx, vy, t, life, size, wob; };
    void draw(juce::Rectangle<int>);
    void blow(float dt, int ney, float breath);
    void menu();
    void set(int param, int v);
    Panel &panel; Row row[3]; pics::Rgb dark, shine, mask; juce::Image out; std::vector<Grain> grains; float gem[24] {}, dgem[24] {}, due = 0; int hover = -1, seenDisc = -1; bool first = true; juce::Random rnd { 7 };
};
class Help : public swtd::HelpButton
{
public:
    using swtd::HelpButton::HelpButton;
    void paint(juce::Graphics &) override;
};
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
    void show(int p); void say(const juce::String &t, double ms = 1300);
    void choose(int inst);
    void tick(float dt);
    WuestenwindProcessor &proc;
    juce::OwnedArray<Control> controls; juce::OwnedArray<Pearl> pearls;
    Desert window;
    swtd::KofiButton kofi; Help help { "wuestenwind" };
    juce::Image back, tag; std::vector<juce::Image> knob; double px = 0; int knobSize = 0; juce::Typeface::Ptr face;
private:
    void timerCallback() override;
    void menu(); void done(bool keep);
    juce::TextEditor entry; int shown = -1; juce::String seen, note; double noteEnd = 0, last = 0;
};
}
class WuestenwindEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit WuestenwindEditor(WuestenwindProcessor &);
    ~WuestenwindEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff0b0a0a)); }
    void resized() override;
    void sharp() { stopTimer(); timerCallback(); }
    ww_ui::Panel panel;
private:
    void timerCallback() override;
    std::unique_ptr<swtd::Tips> tips; std::unique_ptr<swtd::ValueEntry> values;
    double wanted() const;
    WuestenwindProcessor &proc; bool ready = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WuestenwindEditor)
};
