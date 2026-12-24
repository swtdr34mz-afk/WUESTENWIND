# HANDOFF - WÜSTENWIND (ney: recorded tones, moved by a live player; the air is calculated)

## State (24.12.2026)
- Plugin (VST3/AU/LV2/Standalone, code Wstw) with sound engine 3, SCALE, its own panel. PR 1 with `test` + `hold`: Windows test version 2 is out. Do not merge or release before the owner says so.
- Engine 3 = the approved listening round 5, made live, plus what the owner asked for on top: INIT without any room, drier, woodier, brighter, wilder.
- Presets INIT, CARAVAN (solo), NIGHT DUNES (chords), DEEP WELL (bass). SLIDE is 0 everywhere. SCALE is off at the start, HIJAZ on D is set.

## What the owner wants (from the listening rounds)
- Engines 1 and 2 (all computed) were rejected. Tone changes like a finger on a hole, quick and precise, always. Air: behind the tone, warm, damp, never a hiss, never even, no pitch in it; quieter and darker than in his own references. Friction of breath and raw cane, dry.
- Held tones try to break out, released ones tip into a neighbour, never twice alike, controlled. Must work on a plain keyboard (Launchkey 61, no MPE); the mod wheel gives more.
- Examples: ONE file, say what is in it, single and bound tones, never an original recording.

## Code
- `dsp/ney.h`: `Bank` (tones + five noise loops), `Voice`, `Players`. `begin` / `event` / `letGo` = the player's own gestures, `control` = 1500 times a second (pitch, strength, breath), `inStep` = a new recording enters in phase, crack = octave by adding the wave half a period later. LIFE + wheel = `wild()`. LOW and BASS = the same tones slower (SHIFT).
- `tools/recorded/breath.py` = the model (Python), `bake.py` writes `res/tones.raw` + `dsp/tones.inc` from `res/notes` (decode the flacs to wav, folder in `NEY_REF`). Colour of the tone: FIX in bake.py. Colour of the air: L in `Bank::make`.
- `tools/build.sh`, then `live.py OUT.wav` (the test piece on the plugin's own core), `clicks.py`, `tuning.py`. In `tools/recorded`: `air.py` (overtones, air per octave), `trans.py` (tone changes), `ends.py` (break-outs), `airlife.py`.
- `src/PluginProcessor.cpp`: `play` maps the key through maqam.h once, when it goes down (`tone[]`), `stop` lets the same tone go; `tellScale` = the neighbours a finger may brush. SCALE, WHITE KEYS, MAQAM, ROOT, VOLUME, MPE are not part of a sound.
- Test: `cmake -B build-tools -DWW_TOOLS=ON -DWW_FORMATS=VST3`, target `ww_test [picture dir]`.

## Panel
- `tools/design/desert.py` (dark|glow|ids), `front.py` (panel|knob), `assets.py RENDERDIR ../../res/gui` (also writes `src/Keys.h`), `icon.py`. `pip install bpy scipy`, about 60 minutes on two cores.
- `Desert` in src/PluginEditor.cpp: light of the holes (`glow.jpg` per hole by column), embers, sand, stones of the disc. Click the glass: scale; a stone or name: root.

## Learned
- Real tones, not painted ones: every all-computed solo wind was rejected.
- Whatever depends on a jump (pitch, dip, strength at a new note) must be carried over or smoothed, or it clicks: `carry`, `holeS`, `enS`.
- A label on the panel changes in 20 seconds: front.py with a render border, then paste into panel.jpg.

## Open
- Feedback on test version 2. Only key 64 is a true deep recording; more deep ones (CC0 / CC BY) would help.
- Before 1.0: section zoom, welcome card, full manual + homepage card (credits!), plugin checker. Not checked: a DAW, a real MPE keyboard, a Mac.
- Name checked only by a short web search, not in the trademark register.
