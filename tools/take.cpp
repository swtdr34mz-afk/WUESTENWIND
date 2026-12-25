/* SPDX-License-Identifier: GPL-3.0-or-later
 * One long take of all a player does, with every start sound and every ney, as raw floats: take FILE [same|window]. Two versions sound the same when the files are the same.
 * same: with fixed settings, so only the engine is compared; window: with the panel open and moving. */
#include "../src/PluginEditor.h"
#if ! __has_include("../src/HotWind.h")
 #define NO_WIND 1        /* (a version from before the wind: only the sound) */
#endif
#include <cstdio>
int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui; FILE *f = fopen(argv[1], "wb"); const juce::String how(argc > 2 ? argv[2] : ""); const bool same = how == "same";
    for (double sr : { 44100.0, 48000.0 }) for (int prog = -1; prog < 4; prog++) for (int inst = 0; inst < (prog < 1 ? 3 : 1); inst++) {
        WuestenwindProcessor p; p.setPlayConfigDetails(0, 2, sr, 480); p.prepareToPlay(sr, 480); if (prog >= 0) p.setCurrentProgram(prog);
        auto set = [&](int q, float v) { p.param(q)->setValueNotifyingHost(p.param(q)->convertTo0to1(v)); }; if (inst) set(wwp::INST, (float)inst);
        if (prog < 1) { set(wwp::REED, .65f); set(wwp::AIR, .5f); set(wwp::LIFE, .6f); set(wwp::VIB, .5f); set(wwp::RATE, 4.6f); set(wwp::SLIDE, 0); set(wwp::WOOD, .7f); set(wwp::WARM, .5f); set(wwp::ROOM, 0); set(wwp::SIZE, .5f); } set(wwp::SCALE, 0);      /* the start values of version 5 */
        if (same) { set(wwp::REED, .65f); set(wwp::SLIDE, 0); set(wwp::ROOM, .2f); set(wwp::SIZE, .5f); } set(wwp::SCALE, 0);
        const int low = inst == 2 || prog == 3 ? 45 : inst == 1 || prog == 2 ? 55 : 62; juce::AudioBuffer<float> b(2, 480);
        std::unique_ptr<juce::AudioProcessorEditor> e(how == "window" ? p.createEditor() : nullptr); 
#ifndef NO_WIND
        if (auto *w = dynamic_cast<WuestenwindEditor *>(e.get())) w->panel.air.still = true;
#endif
        for (int i = 0; i < 1400; i++) { juce::MidiBuffer m; auto on = [&](int n, float v) { m.addEvent(juce::MidiMessage::noteOn(1, low + n, v), 0); }; auto off = [&](int n) { m.addEvent(juce::MidiMessage::noteOff(1, low + n), 0); };
            switch (i) { case 10: on(0, .7f); break; case 210: off(0); break; case 260: on(3, .8f); break; case 280: off(3); break; case 285: on(4, .8f); break; case 305: off(4); break; case 310: on(7, .9f); break; case 420: on(5, .6f); off(7); break; case 440: on(12, .8f); off(5); break; case 460: on(9, .5f); off(12); break;
                case 620: m.addEvent(juce::MidiMessage::controllerEvent(1, 1, 110), 0); break; case 800: m.addEvent(juce::MidiMessage::channelPressureChange(1, 100), 0); break; case 1000: off(9); m.addEvent(juce::MidiMessage::controllerEvent(1, 1, 0), 0); break; default: break; }
            if (auto *w = dynamic_cast<WuestenwindEditor *>(e.get()); w != nullptr && i % 8 == 0) w->panel.tick(.04f);
            p.processBlock(b, m); fwrite(b.getReadPointer(0), 4, 480, f); fwrite(b.getReadPointer(1), 4, 480, f); }
    }
    fclose(f); return 0;
}
