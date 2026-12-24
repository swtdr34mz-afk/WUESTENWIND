# HANDOFF - WÜSTENWIND (ney, all computed, no samples)

## State (23.12.2026)
- 24.12.2026: the computed ney was rejected ("sounds terrible"). New way: RECORDED tones moved by a player, `tools/recorded/breath.py`. One example is out, waiting for the verdict. Panel and plugin stay, only the sound core changes. Do not merge or release.
- Rules from the owner: tone changes like a finger on a hole, quick and precise, as the standard; the air warm, never hissing or splashing. Measured on two private ney references (never in the repo): deep register 59-67, 18-46 ms from tone to tone, the body of the tone drops 4-6 dB meanwhile and the air gets quieter, nearly no vibrato, slow beginnings from below, big hall.
- Round 5 (24.12.2026): round 4 had the air "too noticeable, too hissy, too much in front". Now 14 dB less above 2.5 kHz, 4 to 7 dB less warmth, pushes half as big, slower and tied to the tone; the high overtones went down with it, else they stick out. Waiting for the verdict. So the owner's taste is clearly quieter and darker than his own references: do not match the air to them.
- Round 4 (24.12.2026): "the air is too even and too much, a hiss instead of a push of breath, must be warmer and wetter". Now the air comes in pushes (`push` in play(): strong at the start, sinks by about 10 dB, leans in again at uneven times, a warm rest after the tone) and out of the mouth (`rub()`: three wide hollows 230-1700 Hz, soft damp lumps, highs only while it is pushed). Air moves like in reference 1 now (`airlife.py`). TOP = highs, WET = mouth, ROUGH = cane. Waiting for the verdict.
- Round 3 (24.12.2026): air and friction of round 2 "please very much". Missing was the player: a held tone that tries to break out, a tone that tips into a neighbour when let go. Now `Soul` in breath.py: begin / hold / end, only knows key down, key up and the wheel, so it can run live from a plain keyboard (must work on a Launchkey 61, no MPE). Without the wheel already there, not on every tone, never twice the same, never far off; the mod wheel gives more. Sizes measured on the references (`ends.py`): 25-70 cents, 40-170 ms, 1-4 in a long tone. Variety over 1500 tones: `soulcheck.py`. The terms: kaydirma (glide), carpma (the finger that brushes a hole). Waiting for the verdict, then C++: `Soul` goes into the live player, neighbours come from the chosen SCALE, CC1 drives it (today CC1 is breath/vibrato).
- Round 2 (24.12.2026): "strange overtones in the breath, too tonal", wants it drier, friction between raw cane and flat, pressed breath, like a carpet. So the air is no longer taken from the recordings: `rub()` makes it (dense noise without pitch, squeezed, pulsing with the wave, rubbing on the tone; CARPET = its curve per octave, ROUGH = friction). Overtones above the 5th 8 to 24 dB down, room halved. Waiting for the verdict.
- Tones: `res/notes`, the ones above key 70 at half speed (= a tube twice as long), overtones and air then sit within a few dB of the references. Only key 64 is a true deep recording: more deep ones would help. Tone and air are two layers (comb over 11 waves), all air is brought to one colour. Check: `trans.py`, `air.py`. Next: C++ after HEILIGS-BLECHLE `dsp/flow.h`.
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
