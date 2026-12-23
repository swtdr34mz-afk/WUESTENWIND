# HANDOFF - WÜSTENWIND (ney, all computed, no samples)

## State (23.12.2026)
- SECOND engine: a real ney taken apart (11 notes E4..D6) and played by calculation. Listening round 2 is out (6 examples, no. 6 = real / ours in turn).
- Sound core only: no plugin, no panel, no PR yet.
- First of three separate plugins: WUESTENWIND (ney), then TRAUERKLOSS (duduk), then ZUPFKUCHEN (oud). SCALE, room and shell are built here so the others can take them.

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

## Learned
- Always put the real one next to ours as a picture (spectrogram): the first engine had the overtones upside down (2nd louder than the ground tone), the air was a flat carpet.
- Air bands must be steep (two filters in a row), every second one with turned sign, or they leak and cancel.
- A real beginning: pitch off by up to a semitone for 40 ms, full tone only after about 200 ms.

## Open
- Feedback on round 2. NOT measured: everything below E4, the LOW and BASS NEY (same column, scaled) and soft against loud (only one strength recorded).
- SCALE in the plugin: map before noteOn, remember the tone per held key (switching while a key is held), two keys on one tone, tests for all scales x roots x keys.
- Then: shell from PUSTEKUCHEN (CMakeLists, src, common), listening version with labels `test` + `hold`, panel, presets, manual, homepage.
- Name checked only by a short web search, not in the trademark register.
