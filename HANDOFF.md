# HANDOFF - WÜSTENWIND (ney, all computed, no samples)

## State (23.12.2026)
- PARKED for good in this form: the computed ney was rejected (24.12.2026, "sounds terrible"). If taken up again: recorded tones, as in TRAUERKLOSS tools/recorded. Do not merge or release.
- Plugin (VST3/AU/LV2/Standalone, code Wstw) with sound engine 2, SCALE and its own panel. PR with `test` + `hold`: the first Windows version to play.
- 3 instruments: NEY, LOW NEY, BASS NEY. Presets INIT, CARAVAN (solo), NIGHT DUNES (chords), DEEP WELL (bass). SCALE is off at the start, HIJAZ on D is set.
- Sister plugins: TRAUERKLOSS (duduk, engine from here), then ZUPFKUCHEN (oud).

## Decided
- Based on PUSTEKUCHEN's solo engine (`dsp/alive.h`, branch test/first-sound, 0d8c886).
- SCALE button on the panel, next to it scale and root: ON = only tones of the Arabic scale come out of the keyboard. Two ways: SNAP (default), WHITE KEYS.
- Never shrill (nothing biting above 5 kHz).

## Code
- `dsp/ney.h`: the player. `sheet()` = colour of a key at one strength of breath, `Bands` = air in 20 steep third octaves through the tube, `step()` = how notes begin (START), live, bind, slide, end. `noteOn(..., cents)` = quarter tones.
- `dsp/measured.inc`: written by tools, never by hand. `dsp/maqam.h`: 8 scales, SNAP and WHITE KEYS.
- `tools/build.sh`, then `check.py` (tuning), `demo.py [1-6]` (examples to /tmp/ney/).
- New recordings: `<midi>.wav` 48 kHz mono in a folder -> `dissect.py DIR X.pkl` -> `extract.py X.pkl ../dsp/measured.inc` -> `match.py X.pkl 5` (closed loop, 5 min), `match.py X.pkl 4 go` (continue; corrections in /tmp/cor.npy).
- Source: github.com/Recipely-Team/airfret, commit 0c0d4cd, public/samples/ney (untouched beginnings; the later versions have edited attacks). Credit in the README, must go into the manual too.

- `src/PluginProcessor.cpp`: `play` maps the key through maqam.h once, when it goes down (`tone[]`), `stop` lets the same tone go. SCALE, WHITE KEYS, MAQAM, ROOT, VOLUME, MPE are not part of a sound.
- Test: `cmake -B build-tools -DWW_TOOLS=ON -DWW_FORMATS=VST3`, target `ww_test [picture dir]`: tuning, slides, MPE, every scale x root x key, changes under held keys, state, panel pictures.

## Panel
- `tools/design/desert.py` (dark|glow|ids), `front.py` (panel|knob), `assets.py RENDERDIR ../../res/gui` (also writes `src/Keys.h`), `icon.py`. `pip install bpy scipy`, about 60 minutes on two cores.
- `Desert` in src/PluginEditor.cpp: light of the holes (`glow.jpg` per hole by column), embers, sand, stones of the disc. Click the glass: scale; a stone or name: root.

## Learned
- Always put the real one next to ours as a picture (spectrogram): the first engine had the overtones upside down (2nd louder than the ground tone), the air was a flat carpet.
- Air bands must be steep (two filters in a row), every second one with turned sign, or they leak and cancel.
- A real beginning: pitch off by up to a semitone for 40 ms, full tone only after about 200 ms.

## Open
- Feedback on round 2. NOT measured: everything below E4, the LOW and BASS NEY (same column, scaled) and soft against loud (only one strength recorded).
- Before 1.0: section zoom, welcome card, full manual + homepage card, plugin checker. Not checked: a real MPE keyboard, a DAW, a Mac.
- Name checked only by a short web search, not in the trademark register.
