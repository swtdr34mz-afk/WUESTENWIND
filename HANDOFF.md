# HANDOFF - WÜSTENWIND (ney: the player of PUSTEKUCHEN, coloured by a real ney, all calculated)

## State (26.12.2026)
- Plugin (VST3/AU/LV2/Standalone, code Wstw) with sound engine 4, SCALE, its own panel. PR 1 with `test` + `hold`: released by the owner's word on 25.12.2026 (test version 10 without its comparison sound).
- Engine 3 (recorded tones, commit 28d3219) was rejected for its note changes: a new pitch stood after 75 ms, in lines with small gaps it leaned and fell. Engine 4 = `dsp/alive.h` of PUSTEKUCHEN note for note (19 ms, the same numbers), plus the ney.
- SOLO only (decided 24.12.2026): no POLY mode, no chords. REED took its place on the panel.
- INIT = start values = the owner's picture of 25.12.2026 (SCALE on HIJAZ/D, REED .87, SLIDE .22, AIR .57, LIFE .31, WOOD .85, VIB .65, RATE 5.5, WARM .26, ROOM .33, SIZE .51). CARAVAN, NIGHT DUNES (low), DEEP WELL (bass) stand on the start values of version 5 (`FIVE`), so changing INIT never changes them.
- "It sounds different from version 5" (said three times) was never the engine: the delivered files 5 and 9 are the same bit for bit in a host under Windows, live, panel open, fresh and with the owner's settings (tools/shipped.py). It was the settings: SCALE on gives five of twelve keys another tone (in HIJAZ on D: C# E F G# B), SLIDE .22 makes a bound change last about 95 ms instead of 11. Guards: workflow "same sound" (Windows against 0b2a82e), `ww_test` against `tools/version5.inc`. Windows and Linux differ from each other (order of the dice).

## What the owner wants (from the listening rounds)
- Exactly PUSTEKUCHEN, only Arabic. Note changes like any flute: nothing leans, flicks or falls between notes. Test "a line with small gaps" guards it.
- Untamed INSIDE a held note: tries to break out, brushes a neighbour, tips into the octave, never twice alike, controlled. Plain keyboard, no MPE; the mod wheel gives more.
- Dry, woody, nasal like an oboe or a saxophone, never lovely or dull: REED (oboe table of PUSTEKUCHEN mixed into the overtones) and WOOD (body, friction, pads).
- REJECTED 24.12.2026 (test version 6, commit f08d106, "hört sich schrecklich an"): grains of air knocking on six short wood answers, with the breath pushing the tone harder. The sound went back to version 5 bit for bit; that is the approved base, start values included. The wish itself (feel the stroke of breath touch the wood) is open: only in small steps, one listening example first, never straight into a version.
- Air: behind the tone, warm, damp, in pushes, never an even hiss, no pitch in it. Dry, raw cane. INIT nearly dry, not dull.
- Examples: ONE file, say what is in it, single and bound tones, never an original recording.

## Code
- `dsp/ney.h`: `Solo`, `Players`. From PUSTEKUCHEN: `noteOn`, `noteOff`, `step`, `tick`. New: `sheet` (colour), `event` / `soul` (held notes), `breath` / `blowIn` (pushes), `rub` and `body` (WOOD), `fall` (only after a note longer than .7 s). LIFE + wheel = `wild()`.
- `dsp/measured.inc`: 48 overtones per key, soft and loud, from `tools/recorded/table.py` (run at commit 28d3219).
- `tools/build.sh`, then `demo.py OUT.wav` (listening example), `clicks.py`, `tuning.py`; `tools/recorded/air.py` (overtones, air per octave), `airlife.py`.
- `src/PluginProcessor.cpp`: `play` maps the key through maqam.h once, when it goes down (`tone[]`), `stop` lets the same tone go; `tellScale` = the neighbours a finger may brush. SCALE, WHITE KEYS, MAQAM, ROOT, VOLUME, MPE are not part of a sound.
- `film SECONDS SOUND.wav` (tools/film.cpp): the plugin plays a line and films itself, for showing the panel.
- Test: `cmake -B build-tools -DWW_TOOLS=ON -DWW_FORMATS=VST3`, target `ww_test [picture dir]`.

## Panel (new in 1.2, approved 26.12.2026 from one draft picture)
- Close up: one ney of dry cane with a silver ferrule and red thread, on black hammered metal with an Arabic star pattern under drifted sand; the scale disc is a solar eclipse with 24 stones (12 large, 12 small quarter tones), 11 silver knobs with a wreath of carnelian. REJECTED before: a wide dune landscape, the first panel ("2005"), and the clay ground of 1.0/1.1 ("zu gelbstichig"). The sand stays pale and neutral, never yellow.
- Built like HATSCHI: one Blender/Cycles scene. `panel.jpg` (dark, with the writing), `lit.jpg` (everything alight: `Sky::fit` cuts 37 lamps out of it, half alight = an ember, deep orange, `Lamp::ember`), `corona.jpg` (what the sun gains by the breath), `turns.jpg` (each cap in 24 steps up to the angle where its star repeats, FOLD: the light stands still), `pointer.png` (37 angles), `air.png` (where sand flies, how bright).
- SPLIT with nobody playing: all three names dark, the one that plays burns.
- The wind: `src/HotWind.h` (no JUCE), only the veil in the air, always 1500 wide. `Air` runs it on its own thread, 25 pictures a second at most, nothing while nobody plays (8 s after the last note, 6 s after the mouse moved) or the window is hidden.
- New pictures: push a branch `art/...`: `.github/workflows/art.yml` renders the 61 shares of `tools/design/jobs.txt` (about half an hour, artifacts for 5 days). Put all .exr in one folder, then in `tools/design`: `python3 assets.py FOLDER ../../res/gui` (also writes `src/Keys.h` and all writing; 10 seconds, enough for a changed label). `scene.py` = the scene, `ornament.py` = star pattern, sand field, caps and all places, `draft.py` / `look.py` = a quick look.
- Measured with `paint_bench` here without a graphics card: 17 ms a picture at 1500; Windows: workflow "paint time".

## Learned
- What sounds like an app: overtones that move together. Measured with `tools/recorded/inner.py FILE` on real neys: every overtone moves alone (correlation about 0) by 2 to 3 dB at every speed up to 45 Hz, the pitch trembles 4 to 7 cents, the same key differs 4 to 5 dB in colour each time, overtones speak before the ground tone. The fast part and everything above overtone 7 stand below the measured numbers on purpose (there the recording is mostly air; at full size the top gurgles). `WA WB WC JM`, `tint`, `vg`, `speak`, `first` in ney.h are set to that. Before: 0.7 together, 0.6 to 1 dB. Nothing faster than 45 Hz: that is heard as noise.
- `paint` keeps the loudness while the colour changes. `speak` / `first` only after a rest, or the note changes suffer.
- Never too much on top (above 6 kHz at least 50 dB below the tone).
- Test examples with small gaps between the keys, as people really play: overlapping keys hid what was wrong with engine 3.
- Whatever depends on a jump at a new note (vibrato, breath) must be smoothed, or it clicks.

## Open
- 1.1 (approved 25.12.2026 as test version 11): SPLIT, the three neys share the keyboard (`neyFor`: NEY from A3, LOW NEY from E3, BASS NEY below; `Players::across` lets a bound line go on in the same voice, only the colour moves). On from the start and in INIT, off in the other three sounds, in projects and user sounds from 1.0. From A3 up nothing changes, bit for bit. Listening example: `take FILE neys`.
- Not checked: a DAW, a real MPE keyboard, a real Mac. On the slow Mac runner closing the window took 0.6 s and the wind 20 ms a picture.
- 1.0 is out (25.12.2026): release with all files, homepage card, manual, Discord post. Homepage pictures: `panel.png` of the build; the manual's from `panel-large.png`.
- From the independent check, left as it is: the welcome card has the common look of all plugins; at double size the sand's rim is coarser than the rest (it is always worked out 1500 wide).
- Name checked only by a short web search, not in the trademark register.

## BREATH (January 2027)
- What blows: AUTO (as before, same sound), aftertouch, or one CC alone from silence to full, with Learn. Shared code: `common/SwtdBreath.h`, test `common/tools/breath_test.h`. Kept with the project (property `breath`), not a parameter, not part of a sound.
- The switch stands in the star of the floor beside VOLUME.
- Approved on 1 January 2027, released together with the other seven wind instruments (one shared Discord post).
