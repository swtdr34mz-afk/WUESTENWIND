/* SPDX-License-Identifier: GPL-3.0-or-later
 * The plugin plays a line and films itself: film SECONDS SOUND.wav | ffmpeg -f rawvideo -pix_fmt bgr24 -s 1500x960 -r 25 -i - -i SOUND.wav -c:v libx264 -crf 19 -pix_fmt yuv420p -c:a aac -b:a 192k -shortest OUT.mp4 */
#include "../src/PluginEditor.h"
int main(int argc, char **argv)
{
    if (argc < 3) return 1;
    juce::ScopedJuceInitialiser_GUI gui; WuestenwindProcessor p; const int sr = 48000, block = sr / 25; p.setPlayConfigDetails(0, 2, sr, block); p.prepareToPlay(sr, block);
    std::unique_ptr<juce::AudioProcessorEditor> e(p.createEditor()); auto &ed = dynamic_cast<WuestenwindEditor &>(*e); ed.panel.air.still = true; e->setSize(1500, 960); ed.sharp();
    static const struct { double from, to; int key; float v; } LINE[] = { { 1.2, 2.9, 74, .7f }, { 2.9, 3.15, 75, .8f }, { 3.15, 3.4, 78, .8f }, { 3.4, 5.6, 79, .85f }, { 5.6, 5.85, 78, .7f }, { 5.85, 6.1, 75, .7f }, { 6.1, 8.0, 74, .75f }, { 8.5, 8.8, 81, .85f }, { 8.8, 9.05, 82, .85f }, { 9.05, 11.2, 81, .95f } };
    const int frames = (int)(25 * juce::String(argv[1]).getDoubleValue()); juce::File f(juce::File::getCurrentWorkingDirectory().getChildFile(argv[2])); f.deleteFile(); juce::FileOutputStream o(f);
    { const int n = frames * block * 4; o.write("RIFF", 4); o.writeInt(36 + n); o.write("WAVEfmt ", 8); o.writeInt(16); o.writeShort(1); o.writeShort(2); o.writeInt(sr); o.writeInt(sr * 4); o.writeShort(4); o.writeShort(16); o.write("data", 4); o.writeInt(n); }
    juce::AudioBuffer<float> b(2, block); std::vector<char> row(1500 * 3 * 960);
    for (int i = 0; i < frames; i++) {
        juce::MidiBuffer m; for (auto &n : LINE) { if (const int a = (int)(n.from * sr) - i * block; a >= 0 && a < block) m.addEvent(juce::MidiMessage::noteOn(1, n.key, n.v), a); if (const int a = (int)(n.to * sr) + 400 - i * block; a >= 0 && a < block) m.addEvent(juce::MidiMessage::noteOff(1, n.key), a); }
        p.processBlock(b, m); for (int k = 0; k < block; k++) for (int c = 0; c < 2; c++) o.writeShort((short)juce::roundToInt(32000 * juce::jlimit(-1.0f, 1.0f, b.getSample(c, k)))); ed.panel.tick(1.0f / 25);
        const auto im = e->createComponentSnapshot(e->getLocalBounds()).convertedToFormat(juce::Image::RGB); const juce::Image::BitmapData d(im, juce::Image::BitmapData::readOnly);
        for (int y = 0; y < 960; y++) for (int x = 0; x < 1500; x++) std::memcpy(&row[(size_t)((y * 1500 + x) * 3)], d.getPixelPointer(x, y), 3);
        fwrite(row.data(), 1, row.size(), stdout);
    }
    return 0;
}
