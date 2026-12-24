# HANDOFF - WÜSTENWIND (ney: the player of PUSTEKUCHEN, coloured by a real ney, all calculated)

## State (24.12.2026)
- Plugin (VST3/AU/LV2/Standalone, code Wstw) with sound engine 4, SCALE, its own panel. PR 1 with `test` + `hold`: Windows test version 7 = sound of version 5 with the owner's settings. Do not merge or release before the owner says so.
- Engine 3 (recorded tones, commit 28d3219) was rejected for its note changes: a new pitch stood after 75 ms, in lines with small gaps it leaned and fell. Engine 4 = `dsp/alive.h` of PUSTEKUCHEN note for note (19 ms, the same numbers), plus the ney.
- SOLO only (decided 24.12.2026): no POLY mode, no chords. REED took its place on the panel.
- Presets INIT, CARAVAN, NIGHT DUNES (low), DEEP WELL (bass). INIT = the start values = the owner's own setting (24.12.2026): SCALE on (HIJAZ on D), REED .83, SLIDE .28, MIX .06, SIZE .28; SLIDE is 0 in the other three.

## What the owner wants (from the listening rounds)
- Exactly PUSTEKUCHEN, only Arabic. Note changes like any flute: nothing leans, flicks or falls between notes. Test "a line with small gaps" guards it.
- Untamed INSIDE a held note: tries to break out, brushes a neighbour, tips into the octave, never twice alike, controlled. Plain keyboard, no MPE; the mod wheel gives more.
- Dry, woody, nasal like an oboe or a saxophone, never lovely or dull: REED (oboe table of PUSTEKUCHEN mixed into the overtones) and WOOD (body, friction, pads).
- REJECTED 24.12.2026 (test version 6, commit f08d106, "hört sich schrecklich an"): grains of air knocking on six short wood answers, with the breath pushing the tone harder. The sound went back to version 5 bit for bit; that is the approved base. The wish itself (feel the stroke of breath touch the wood) is open: only in small steps, one listening example first, never straight into a version.
- Air: behind the tone, warm, damp, in pushes, never an even hiss, no pitch in it. Dry, raw cane. INIT nearly dry, not dull.
- Examples: ONE file, say what is in it, single and bound tones, never an original recording.

## Code
- `dsp/ney.h`: `Solo`, `Players`. From PUSTEKUCHEN: `noteOn`, `noteOff`, `step`, `tick`. New: `sheet` (colour), `event` / `soul` (held notes), `breath` / `blowIn` (pushes), `rub` and `body` (WOOD), `fall` (only after a note longer than .7 s). LIFE + wheel = `wild()`.
- `dsp/measured.inc`: 48 overtones per key, soft and loud, from `tools/recorded/table.py` (run at commit 28d3219).
- `tools/build.sh`, then `demo.py OUT.wav` (listening example), `clicks.py`, `tuning.py`; `tools/recorded/air.py` (overtones, air per octave), `airlife.py`.
- `src/PluginProcessor.cpp`: `play` maps the key through maqam.h once, when it goes down (`tone[]`), `stop` lets the same tone go; `tellScale` = the neighbours a finger may brush. SCALE, WHITE KEYS, MAQAM, ROOT, VOLUME, MPE are not part of a sound.
- Test: `cmake -B build-tools -DWW_TOOLS=ON -DWW_FORMATS=VST3`, target `ww_test [picture dir]`.

## New panel (draft, 24.12.2026, waits for the owner's word; the plugin still shows the old one)
- Asked for: not "2005", something huge; sand that moves in the wind; close up, more wood, more detail, heat, a desert you can see is dry. A wide dune landscape was rejected.
- Draft: a giant dry reed with the knobs in its finger holes (embers show the value), three neys on cracked clay, a slice of olive wood as the disc of the scales, a weathered board on top. The breath is the wind.
- `tools/design/heat.py OUT 100 SPP pos|sand|glow|look` (Blender passes, one after the other, about 15 minutes; 4 GB each), `heat_wind.cpp` (everything that moves, no JUCE, meant for the plugin), `heat_film.py OUT FILM.mp4 13` (needs `g++ -O3 -march=native -ffast-math -std=c++17 -shared -fPIC heat_wind.cpp -o /tmp/gui/heat.so`).
- Before it goes in: a frame takes far too long for live use (full size, one thread). Half size for the moving layers, only while something moves, measured under Windows.

## Panel
- `tools/design/desert.py` (dark|glow|ids), `front.py` (panel|knob), `assets.py RENDERDIR ../../res/gui` (also writes `src/Keys.h`), `icon.py`. `pip install bpy scipy`, about 60 minutes on two cores.
- `Desert` in src/PluginEditor.cpp: light of the holes (`glow.jpg` per hole by column), embers, sand, stones of the disc. Click the glass: scale; a stone or name: root.

## Learned
- What sounds like an app: overtones that move together. Measured with `tools/recorded/inner.py FILE` on real neys: every overtone moves alone (correlation about 0) by 2 to 3 dB at every speed up to 45 Hz, the pitch trembles 4 to 7 cents, the same key differs 4 to 5 dB in colour each time, overtones speak before the ground tone. The fast part and everything above overtone 7 stand below the measured numbers on purpose (there the recording is mostly air; at full size the top gurgles). `WA WB WC JM`, `tint`, `vg`, `speak`, `first` in ney.h are set to that. Before: 0.7 together, 0.6 to 1 dB. Nothing faster than 45 Hz: that is heard as noise.
- `paint` keeps the loudness while the colour changes. `speak` / `first` only after a rest, or the note changes suffer.
- Never too much on top (above 6 kHz at least 50 dB below the tone).
- Test examples with small gaps between the keys, as people really play: overlapping keys hid what was wrong with engine 3.
- Whatever depends on a jump at a new note (vibrato, breath) must be smoothed, or it clicks.
- A label on the panel changes in 20 seconds: front.py with a render border, then paste into panel.jpg.

## Open
- Feedback on test version 7.
- Before 1.0: section zoom, welcome card, full manual + homepage card (credits!), plugin checker. Not checked: a DAW, a real MPE keyboard, a Mac.
- Name checked only by a short web search, not in the trademark register.
