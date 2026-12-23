# HANDOFF - WÜSTENWIND (ney, all computed, no samples)

## State (23.12.2026)
- Sound core only, listening round 1 is out (5 examples). No plugin, no panel, no PR yet.
- First of three separate plugins: WUESTENWIND (ney), then TRAUERKLOSS (duduk), then ZUPFKUCHEN (oud). SCALE, room and shell are built here so the others can take them.

## Decided
- Based on PUSTEKUCHEN's solo engine (`dsp/alive.h`, branch test/first-sound, 0d8c886).
- SCALE button on the panel, next to it scale and root: ON = only tones of the Arabic scale come out of the keyboard. Two ways: SNAP (default), WHITE KEYS.
- Never shrill (nothing biting above 5 kHz).

## Code
- `dsp/ney.h`: the player. NEY (C4 up), LOW NEY (G3), BASS NEY (C3). `sheet()` = colour of the three registers, `pipe` = the tube the breath rings in, `noteOn(..., cents)` = quarter tones.
- `dsp/maqam.h`: 8 scales, SNAP and WHITE KEYS. `dsp/measured.inc`: a measured concert flute (VSCO 2 CE, CC0), the starting point.
- Build for the tools: `g++ -O3 -march=native -ffast-math -fno-finite-math-only -std=c++17 -shared -fPIC tools/ney_c.cpp -o /tmp/ney.so`, then in `tools/`: `check.py` (tuning, overtones, air), `demo.py [1-5]` (examples to /tmp/ney/).

## Open
- Feedback on round 1. The overtones of a real ney are NOT measured, they are shaped by ear and physics: a dry recording would help.
- SCALE in the plugin: map before noteOn, remember the tone per held key (switching while a key is held), two keys on one tone, tests for all scales x roots x keys.
- Then: shell from PUSTEKUCHEN (CMakeLists, src, common), listening version with labels `test` + `hold`, panel, presets, manual, homepage.
- Name checked only by a short web search, not in the trademark register.
