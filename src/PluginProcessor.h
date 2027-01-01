/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WUESTENWIND) */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "ney.h"
#include "maqam.h"
#include "SwtdMidiLearn.h"
#include "SwtdBreath.h"

namespace wwp {
enum Param { INST, REED, AIR, LIFE, VIB, RATE, SLIDE, WOOD, WARM, ROOM, SIZE, VOL, MPE, SCALE, WHITE, MAQAM, ROOT, SPLIT, NPARAM };
inline bool isSwitch(int p) { return p == MPE || p == SCALE || p == WHITE || p == SPLIT; }
enum { NINSTR = ww::alive::NA };
inline const char *instName(int i) { return ww::alive::NAME[i]; }
inline const char *noteName(int pc) { static const char *const N[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; return N[((pc % 12) + 12) % 12]; }
juce::String shownAs(int param, float value);
inline bool ofTheSound(int p) { return p < VOL || p == SPLIT; }        /* the scale and its root belong to the piece, not to the sound */
struct Def { const char *id, *name; float lo, hi, def; const char *unit; };
/* the start values = INIT = the owner's own setting, read from his picture (25.12.2026) */
inline const Def DEF[NPARAM] = {
    { "inst", "INSTRUMENT", 0, NINSTR - 1, ww::alive::NEY, "" }, { "reed", "REED", 0, 1, .87f, "" },
    { "air", "AIR", 0, 1, .57f, "" }, { "life", "LIFE", 0, 1, .31f, "" }, { "vib", "VIBRATO", 0, 1, .65f, "" }, { "rate", "RATE", 3, 7, 5.5f, "Hz" },
    { "slide", "SLIDE", 0, 1, .22f, "" }, { "wood", "WOOD", 0, 1, .85f, "" }, { "warm", "WARM", 0, 1, .26f, "" },
    { "room", "ROOM", 0, 1, .33f, "" }, { "size", "SIZE", 0, 1, .51f, "" }, { "vol", "VOLUME", -30, 12, 0, "dB" }, { "mpe", "MPE", 0, 1, 1, "" },
    { "scale", "SCALE", 0, 1, 1, "" }, { "white", "WHITE KEYS", 0, 1, 0, "" }, { "maqam", "MAQAM", 0, maqam::NSCALES - 1, 0, "" }, { "root", "ROOT", 0, 11, 2, "" }, { "split", "SPLIT", 0, 1, 1, "" } };
/* SPLIT: every tone goes to the highest ney that can really play it, so all of them are used: NEY from A3, LOW NEY from E3, BASS NEY below */
inline int neyFor(int key) { for (int i = 0; i < NINSTR; i++) if (key >= ww::alive::BOTTOM[i]) return i; return NINSTR - 1; }
struct Set { int p; float v; };
struct Preset { const char *name; std::vector<Set> set; };
/* test version 5 of 24.12.2026, the approved sound: its start values. All sounds but INIT stand on them, so a change of the start values above changes only INIT */
inline const std::vector<Set> FIVE { { INST, ww::alive::NEY }, { REED, .65f }, { AIR, .5f }, { LIFE, .6f }, { VIB, .5f }, { RATE, 4.6f }, { SLIDE, 0 }, { WOOD, .7f }, { WARM, .5f }, { ROOM, 0 }, { SIZE, .5f }, { SPLIT, 0 } };
inline std::vector<Set> onFive(std::vector<Set> more) { auto v = FIVE; v.insert(v.end(), more.begin(), more.end()); return v; }
inline const std::vector<Preset> &presets()
{
    static const std::vector<Preset> p {
        { "INIT", { { SCALE, 1 } } },
        { "CARAVAN", onFive({ { REED, .50f }, { LIFE, .72f }, { VIB, .58f }, { WOOD, .65f }, { ROOM, .30f }, { SIZE, .60f }, { WARM, .54f } }) },
        { "NIGHT DUNES", onFive({ { INST, ww::alive::LOW_NEY }, { REED, .30f }, { LIFE, .50f }, { VIB, .35f }, { AIR, .52f }, { WOOD, .45f }, { ROOM, .42f }, { SIZE, .66f }, { WARM, .62f } }) },
        { "DEEP WELL", onFive({ { INST, ww::alive::BASS_NEY }, { REED, .70f }, { LIFE, .55f }, { VIB, .40f }, { RATE, 4.2f }, { AIR, .54f }, { WOOD, .80f }, { ROOM, .22f }, { SIZE, .60f }, { WARM, .42f } }) } };
    return p;
}
}
class WuestenwindProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MidiLearn midiLearn;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    WuestenwindProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "WUESTENWIND"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool supportsMPE() const override { return true; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return (int)wwp::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return i >= 0 && i < getNumPrograms() ? wwp::presets()[(size_t)i].name : ""; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::RangedAudioParameter *param(int p) const { return params[p]; }
    float value(int p) const { return raw[p]->load(); }
    uint32_t sounding() const { return tones.load(); }               /* the quarter tones that sound right now, one bit each, C = 0 */
    float breathOf(int i) const { return breathShown[i].load(); }       /* for the picture: how hard each of the three is blown */
    int fingered(int i) const { return noteShown[i].load(); }           /* and the note its fingers hold, -1: none */
    juce::String userName() const { const juce::ScopedLock l(nameLock); return user; }
    void setUserName(const juce::String &n) { const juce::ScopedLock l(nameLock); user = n; }
    double uiScale = 0.0;
    std::atomic<int> program { 0 };
    swtd::Breath blower;      /* what blows: velocity and everything on top, or one chosen controller */
    juce::AudioProcessorValueTreeState apvts;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage &);
    void press(int note, float vel, int ch); void lift(int note);
    void play(int note, float vel, int ch); void stop(int note);
    int wanted() const { return value(wwp::SPLIT) > .5f ? -1 : juce::roundToInt(value(wwp::INST)); }      /* which ney plays; -1: each key its own */
    int neyOf(int key) const { return instNow < 0 ? wwp::neyFor(key) : instNow; }
    void silence(); void choose(); void controls(); void render(float *, float *, int);
    void tellScale();
    ww::alive::Players solo; maqam::Tone tone[128] {}; std::atomic<uint32_t> tones { 0 };
    struct Down { int note = 0; float vel = 0; int ch = 1; };
    Down held[32]; int nheld = 0; bool pedal = false, waits[128] {}, isDown[128] {}; int soloNote = -1, instNow = 0;
    float cc2 = 1, cc11 = 1, wheel = 0, press1 = 0, vol = 1, exprNow = 1, ease = 1; int untilControls = 0;
    juce::RangedAudioParameter *params[wwp::NPARAM] {}; std::atomic<float> *raw[wwp::NPARAM] {};
    std::atomic<float> breathShown[3] {}; std::atomic<int> noteShown[3];
    juce::CriticalSection nameLock; juce::String user; std::vector<float> L, R;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WuestenwindProcessor)
};
