/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WUESTENWIND) */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "ney.h"
#include "maqam.h"
#include "Tones.h"
#include "SwtdMidiLearn.h"

namespace wwp {
enum Param { INST, MODE, AIR, LIFE, VIB, RATE, SLIDE, WOOD, WARM, ROOM, SIZE, VOL, MPE, SCALE, WHITE, MAQAM, ROOT, NPARAM };
inline bool isSwitch(int p) { return p == MPE || p == SCALE || p == WHITE; }
enum { NINSTR = ww::alive::NA };
inline const char *instName(int i) { return ww::alive::NAME[i]; }
inline const char *noteName(int pc) { static const char *const N[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; return N[((pc % 12) + 12) % 12]; }
juce::String shownAs(int param, float value);
inline bool ofTheSound(int p) { return p < VOL; }        /* the scale and its root belong to the piece, not to the sound */
struct Def { const char *id, *name; float lo, hi, def; const char *unit; };
inline const Def DEF[NPARAM] = {
    { "inst", "INSTRUMENT", 0, NINSTR - 1, ww::alive::NEY, "" }, { "mode", "MODE", 0, 1, 0, "" },
    { "air", "AIR", 0, 1, .5f, "" }, { "life", "LIFE", 0, 1, .6f, "" }, { "vib", "VIBRATO", 0, 1, .5f, "" }, { "rate", "RATE", 3, 7, 4.6f, "Hz" },
    { "slide", "SLIDE", 0, 1, 0, "" }, { "wood", "WOOD", 0, 1, .6f, "" }, { "warm", "WARM", 0, 1, .5f, "" },
    { "room", "ROOM", 0, 1, 0, "" }, { "size", "SIZE", 0, 1, .5f, "" }, { "vol", "VOLUME", -30, 12, 0, "dB" }, { "mpe", "MPE", 0, 1, 1, "" },
    { "scale", "SCALE", 0, 1, 0, "" }, { "white", "WHITE KEYS", 0, 1, 0, "" }, { "maqam", "MAQAM", 0, maqam::NSCALES - 1, 0, "" }, { "root", "ROOT", 0, 11, 2, "" } };
struct Set { int p; float v; };
struct Preset { const char *name; std::vector<Set> set; };
inline const std::vector<Preset> &presets()
{
    static const std::vector<Preset> p {
        { "INIT", {} },
        { "CARAVAN", { { LIFE, .72f }, { VIB, .58f }, { WOOD, .55f }, { ROOM, .30f }, { SIZE, .60f }, { WARM, .54f } } },
        { "NIGHT DUNES", { { INST, ww::alive::LOW_NEY }, { MODE, 1 }, { LIFE, .45f }, { VIB, .35f }, { AIR, .52f }, { WOOD, .45f }, { ROOM, .42f }, { SIZE, .66f }, { WARM, .62f } } },
        { "DEEP WELL", { { INST, ww::alive::BASS_NEY }, { LIFE, .55f }, { VIB, .40f }, { RATE, 4.2f }, { AIR, .54f }, { WOOD, .70f }, { ROOM, .22f }, { SIZE, .60f }, { WARM, .42f } } } };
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
    juce::AudioProcessorValueTreeState apvts;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage &);
    void press(int note, float vel, int ch); void lift(int note);
    void play(int note, float vel, int ch); void stop(int note);
    void silence(); void choose(); void controls(); void render(float *, float *, int);
    void tellScale();
    juce::SharedResourcePointer<Tones> tones48; ww::alive::Players solo, group; maqam::Tone tone[128] {}; std::atomic<uint32_t> tones { 0 };
    struct Down { int note = 0; float vel = 0; int ch = 1; };
    Down held[32]; int nheld = 0; bool pedal = false, waits[128] {}, isDown[128] {}; int soloNote = -1, instNow = 0; bool polyNow = false;
    float cc2 = 1, cc11 = 1, wheel = 0, press1 = 0, vol = 1, exprNow = 1, ease = 1; int untilControls = 0;
    juce::RangedAudioParameter *params[wwp::NPARAM] {}; std::atomic<float> *raw[wwp::NPARAM] {};
    std::atomic<float> breathShown[3] {}; std::atomic<int> noteShown[3];
    juce::CriticalSection nameLock; juce::String user; std::vector<float> L, R;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WuestenwindProcessor)
};
