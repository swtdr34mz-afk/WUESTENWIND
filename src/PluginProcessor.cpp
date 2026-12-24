/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WUESTENWIND) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace wwp;
namespace al = ww::alive;

juce::String wwp::shownAs(int p, float v)
{
    if (p == INST) return instName(juce::jlimit(0, NINSTR - 1, juce::roundToInt(v)));
    if (p == MODE) return v > .5f ? "POLY" : "SOLO";
    if (isSwitch(p)) return v > .5f ? "ON" : "OFF";
    if (p == MAQAM) return maqam::SCALES[juce::jlimit(0, maqam::NSCALES - 1, juce::roundToInt(v))].name;
    if (p == ROOT) return noteName(juce::roundToInt(v));
    if (p == VOL) return (v > .05f ? "+" : "") + juce::String(v, 1) + " dB";
    if (p == RATE) return juce::String(v, 1) + " Hz";
    return juce::String(juce::roundToInt(v * 100));
}
juce::AudioProcessorValueTreeState::ParameterLayout WuestenwindProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NPARAM; p++) {
        auto &d = DEF[p]; const juce::ParameterID id { d.id, 1 }; const auto name = juce::String(d.name).toLowerCase();
        if (p == INST || p == MODE || p >= MPE) { juce::StringArray a; for (int i = 0; i <= (int)d.hi; i++) a.add(shownAs(p, (float)i)); l.add(std::make_unique<juce::AudioParameterChoice>(id, name, a, (int)d.def)); continue; }
        l.add(std::make_unique<juce::AudioParameterFloat>(id, name, juce::NormalisableRange<float>(d.lo, d.hi), d.def, juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([p](float v, int) { return shownAs(p, v); })
            .withValueFromStringFunction([p](const juce::String &t) { return t.getFloatValue() * (p == VOL || p == RATE ? 1.f : .01f); })));
    }
    return l;
}
WuestenwindProcessor::WuestenwindProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "WUESTENWIND", layout())
{
    for (auto &n : noteShown) n = -1;
    for (int p = 0; p < NPARAM; p++) { params[p] = apvts.getParameter(DEF[p].id); raw[p] = apvts.getRawParameterValue(DEF[p].id); }
}
bool WuestenwindProcessor::isBusesLayoutSupported(const BusesLayout &l) const { auto o = l.getMainOutputChannelSet(); return o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo(); }
void WuestenwindProcessor::prepareToPlay(double sr, int block)
{
    solo = al::Players(); group = al::Players();
    solo.prepare((float)sr); group.prepare((float)sr); solo.s.mono = true; group.s.mono = false;
    solo.s.volume = .30f; group.s.volume = .16f; { uint32_t x = 0x2f6e2b1u; for (auto *q : { &solo, &group }) { q->dice.s = x += 0x9e3779b9u; q->turn = (float)(x >> 24) / 256.f; } }
    nheld = 0; soloNote = -1; pedal = false; for (auto &t : tone) t = { false, 0, 0, -1 }; std::fill(std::begin(waits), std::end(waits), false); std::fill(std::begin(isDown), std::end(isDown), false);
    cc2 = cc11 = 1; wheel = press1 = 0; ease = 1; untilControls = 0; vol = juce::Decibels::decibelsToGain(value(VOL), -30.0f);
    instNow = juce::roundToInt(value(INST)); polyNow = value(MODE) > .5f;
    L.assign((size_t)juce::jmax(block, 512), 0.f); R = L; setLatencySamples((int)(sr * .003));
}
void WuestenwindProcessor::controls()
{
    auto g = [](float &a, float b) { a += (b - a) * .10f; };
    const float target = juce::jlimit(0.f, 1.f, cc2 * cc11); g(exprNow, target);
    tellScale(); for (auto *q : { &solo, &group }) { auto &s = q->s; g(s.air, value(AIR)); g(s.life, value(LIFE)); g(s.vib, value(VIB)); g(q->wheel, wheel); g(s.vibHz, value(RATE)); s.slide = value(SLIDE); g(s.wood, value(WOOD)); g(s.warm, value(WARM)); g(s.room, value(ROOM)); g(s.size, value(SIZE)); q->expr = exprNow; q->pushKey = press1; q->mpe = value(MPE) > .5f; }
}
/* which neighbours a finger may brush: the tones of the scale; without one the player goes by what was just played */
void WuestenwindProcessor::tellScale()
{
    const bool on = value(SCALE) > .5f; const auto &sc = maqam::SCALES[juce::jlimit(0, maqam::NSCALES - 1, juce::roundToInt(value(MAQAM)))]; const float root = value(ROOT);
    for (auto *q : { &solo, &group }) { q->nSteps = on ? 7 : 0; for (int i = 0; i < 7; i++) q->steps[i] = std::fmod(root + (sc.c[i] + sc.root) * .01f + 12.f, 12.f); }
}
/* another instrument: before the block's notes, so that the first one already belongs to it */
void WuestenwindProcessor::choose() { const int in = juce::roundToInt(value(INST)); const bool poly = value(MODE) > .5f; if (in != instNow || poly != polyNow) { silence(); instNow = in; polyNow = poly; } }
void WuestenwindProcessor::silence() { solo.allOff(); group.allOff(); nheld = 0; soloNote = -1; for (auto &t : tone) t.on = false; std::fill(std::begin(waits), std::end(waits), false); std::fill(std::begin(isDown), std::end(isDown), false); }
/* one line that is bound: the last key wins, letting it go returns to the one still held */
void WuestenwindProcessor::press(int n, float v, int ch) { lift(-1 - n); if (nheld == 32) { for (int i = 1; i < 32; i++) held[i - 1] = held[i]; nheld--; } held[nheld++] = { n, v, ch }; }
void WuestenwindProcessor::lift(int code) { const int n = code < 0 ? -1 - code : code; int k = 0; for (int i = 0; i < nheld; i++) if (held[i].note != n) held[k++] = held[i]; nheld = k; }
/* SCALE: the key becomes a tone of the scale here, once, when it goes down; what already sounds keeps its tone */
void WuestenwindProcessor::play(int n, float v, int ch)
{
    const auto t = maqam::map(n, value(SCALE) > .5f ? (value(WHITE) > .5f ? maqam::WHITE : maqam::SNAP) : maqam::OFF, juce::roundToInt(value(MAQAM)), juce::roundToInt(value(ROOT))); tone[n] = t; if (!t.on) return;
    if (polyNow) { group.noteOff(t.key); group.noteOn(t.key, v * .85f, instNow, ch, t.cents); }
    else { press(n, v, ch); soloNote = n; solo.noteOn(t.key, v, instNow, ch, t.cents); }
}
void WuestenwindProcessor::stop(int n)
{
    if (!tone[n].on) return;
    tone[n].on = false; bool shared = false; for (int i = 0; i < 128 && !shared; i++) shared = tone[i].on && tone[i].key == tone[n].key; if (!shared) group.noteOff(tone[n].key);      /* two keys may hold the same tone */
    lift(n); if (n != soloNote) return;
    if (nheld > 0) { const auto h = held[nheld - 1]; soloNote = h.note; const auto &t = tone[h.note]; if (t.key != tone[n].key || std::abs(t.cents - tone[n].cents) > 1) solo.noteOn(t.key, h.vel, instNow, h.ch, t.cents); } else { solo.noteOff(tone[n].key); soloNote = -1; }
}
void WuestenwindProcessor::handle(const juce::MidiMessage &m)
{
    const int ch = juce::jlimit(1, 16, m.getChannel()); const bool own = value(MPE) > .5f && ch > 1;
    if (m.isNoteOn()) { const int n = m.getNoteNumber(); isDown[n] = true; waits[n] = false; play(n, m.getFloatVelocity(), ch); }
    else if (m.isNoteOff()) { const int n = m.getNoteNumber(); isDown[n] = false; if (pedal) waits[n] = true; else stop(n); }
    else if (m.isPitchWheel()) { const float x = (float)(m.getPitchWheelValue() - 8192) / 8192.f; for (auto *q : { &solo, &group }) if (own) q->bend[ch] = 48 * x; else q->bendAll = 2 * x; }
    else if (m.isChannelPressure()) { const float x = (float)m.getChannelPressureValue() / 127.f; if (own) solo.press[ch] = group.press[ch] = x; else press1 = x; }
    else if (m.isAftertouch()) press1 = (float)m.getAfterTouchValue() / 127.f;
    else if (m.isAllNotesOff() || m.isAllSoundOff()) silence();
    else if (m.isController()) { const float x = (float)m.getControllerValue() / 127.f; switch (m.getControllerNumber()) {
        case 1: wheel = x; break; case 2: cc2 = .05f + 1.05f * x; break; case 11: cc11 = x; break;
        case 64: pedal = x >= .5f; if (!pedal) for (int n = 0; n < 128; n++) if (waits[n]) { waits[n] = false; if (!isDown[n]) stop(n); } break; default: break; } }
}
void WuestenwindProcessor::render(float *l, float *r, int n)
{
    float a[2][32], b[2][32];
    while (n > 0) {
        if (untilControls <= 0) { controls(); untilControls = 32; }
        const int k = juce::jmin(n, untilControls); solo.render(a[0], a[1], k); group.render(b[0], b[1], k); const float to = juce::Decibels::decibelsToGain(value(VOL), -30.0f);
        const float up = 1 - std::exp(-1.f / (.0004f * (float)getSampleRate())), down = 1 - std::exp(-1.f / (.35f * (float)getSampleRate()));
        for (int i = 0; i < k; i++) {
            vol += (to - vol) * .002f; const float x = vol * (a[0][i] + b[0][i]), y = vol * (a[1][i] + b[1][i]);
            /* the groups together may be too loud: eased down, slowly back; the bend at the top is only the last net */
            const float pk = juce::jmax(std::abs(x), std::abs(y)), want = pk > .74f ? .74f / pk : 1.f; ease += (want - ease) * (want < ease ? up : down);
            auto safe = [](float v) { return v > .9f ? .9f + .07f * std::tanh((v - .9f) / .07f) : v < -.9f ? -.9f + .07f * std::tanh((v + .9f) / .07f) : v; };
            l[i] = safe(x * ease); r[i] = safe(y * ease); if (!std::isfinite(l[i]) || !std::isfinite(r[i])) { l[i] = r[i] = 0; ease = 1; } }
        l += k; r += k; n -= k; untilControls -= k; }
}
void WuestenwindProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (L.empty()) return;
    auto out = [&](int from, int to) { while (from < to) { const int c = juce::jmin(to - from, (int)L.size()); render(L.data(), R.data(), c);
        if (buf.getNumChannels() >= 2) { buf.copyFrom(0, from, L.data(), c); buf.copyFrom(1, from, R.data(), c); } else if (buf.getNumChannels() == 1) for (int i = 0; i < c; i++) buf.setSample(0, from + i, .5f * (L[(size_t)i] + R[(size_t)i]));
        from += c; } };
    choose(); int pos = 0;
    for (const auto meta : midi) { const int at = juce::jlimit(0, n, meta.samplePosition); if (at > pos) { out(pos, at); pos = at; } const auto m = meta.getMessage(); if (!midiLearn.handle(m, *this, value(MPE) > .5f && m.getChannel() > 1)) handle(m); }
    if (pos < n) out(pos, n);
    for (int ch = 2; ch < buf.getNumChannels(); ch++) buf.clear(ch, 0, n);
    float e[3] {}; int note[3]; uint32_t age[3] {}, t = 0; std::fill(std::begin(note), std::end(note), -1);
    auto see = [&](int in, int key, bool gate, uint32_t when, float b) { e[in] = juce::jmax(e[in], juce::jlimit(0.f, 1.f, b)); if (gate && (note[in] < 0 || when >= age[in])) { note[in] = key; age[in] = when; } };
    for (auto *q : { &group, &solo }) for (auto &p : q->v) if (p.on) { see(p.in, p.key, p.gate, p.age, p.env * p.curDyn); if (p.gate) t |= 1u << (((juce::roundToInt(24 * std::log2(p.f / 261.6256f)) % 24) + 24) % 24); }
    tones = t;
    for (int i = 0; i < 3; i++) { breathShown[i] = e[i]; noteShown[i] = note[i]; }
}
void WuestenwindProcessor::setCurrentProgram(int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    program = i; setUserName({}); float v[NPARAM]; for (int p = 0; p < NPARAM; p++) v[p] = DEF[p].def; for (auto &s : presets()[(size_t)i].set) v[s.p] = s.v;
    for (int p = 0; p < NPARAM; p++) if (ofTheSound(p)) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(v[p]));
}
void WuestenwindProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto st = apvts.copyState(); st.setProperty("uiScale", uiScale, nullptr); st.setProperty("program", program.load(), nullptr); st.setProperty("user", userName(), nullptr); midiLearn.save(st, *this);
    if (auto x = st.createXml()) copyXmlToBinary(*x, dest);
}
void WuestenwindProcessor::setStateInformation(const void *data, int size)
{
    if (auto x = getXmlFromBinary(data, size)) if (x->hasTagName(apvts.state.getType())) { auto t = juce::ValueTree::fromXml(*x); uiScale = (double)t.getProperty("uiScale", 0.0); program = juce::jlimit(0, getNumPrograms() - 1, (int)t.getProperty("program", 0)); setUserName(t.getProperty("user", "").toString()); midiLearn.load(t, *this); apvts.replaceState(t); }
}
juce::AudioProcessorEditor *WuestenwindProcessor::createEditor() { return new WuestenwindEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new WuestenwindProcessor(); }
