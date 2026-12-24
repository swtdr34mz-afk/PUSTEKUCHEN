# HANDOFF - PUSTEKUCHEN (woodwinds, all computed, no samples)

## State
- Plugin (VST3/AU/LV2/Standalone, code Pstk) runs; with its own panel: an open case of eight 3D woodwinds whose keys follow the fingering, a dandelion that loses seeds to the breath, a grenadilla deck.
- While a group plays, POLY is lit and SOLO leads back to the solo instrument; DEEP CHOIR has no slide and no inhale, but bend and pressure for every finger. The display names the instrument when it is not the loaded sound's own (`soundInst`).
- 10 instruments: 5 flutes (concert .. contrabass), oboe, cor anglais, bassoon, DEEP CHOIR, ENSEMBLE. SOLO binds and slides, POLY plays chords.
- Start values: bass flute, solo. SLIDE is off in every sound (decided 23.12.2026), the knob stays. MPE on: bend 48 semitones, pressure = breath and speed of the slide.

- ENSEMBLE, as it opens: below 57 choir, 57-66 alto flutes, from 67 one bound solo flute (`solo`) plus a flute for every other key held (`top`, `join()`); its levels stand in `controls()`.

## Decided
- The panel's look is approved (23.12.2026): keep it, only add to it.
- DEEP CHOIR (round 2, no. 2) is the signature: its sound never changes. ENSEMBLE stays. Bassoon and bass flute are good.
- No piccolo, no heckelphone. Reeds only pull a note with the lips (short), they never slide long. Pressure hurries a slide, never holds it.
- More air and life for the reeds (they sounded loveless).

## Code
- `dsp/wind.h, tones.h, engine.h`: tube engine (choir). After a change there run `tools/calibrate.cpp` again (`tuning.inc`).
- `dsp/alive.h`: solo engine, 48 overtones that each live on their own, measured levels (`measured.inc`), air, slide.
- `src/PluginProcessor.cpp`: who plays which key (`play`), MIDI, breath, common level. `src/PluginEditor.cpp`: panel.
- Test: `cmake -B build-tools -DPK_TOOLS=ON`, target `pk_test [picture dir]`: start values, tuning at 44.1/48/96 kHz, slides, MPE, wild playing, state.

## Panel
- Section zoom: `src/SectionZoom.h` (the usual one, at most 2.4 times), `Panel::sections`; the front is made a second time, larger, while zoomed (`Panel::fit`, `Look`).
- Tooltips and manual text are generated: homepage `tools/manuals/content.py`, then `tips.py` and `mantext.py`. Do not edit `TipsText.h` / `ManualText.h`.
- `tools/design/winds.py` (open|half|closed|ids|seeds|map), `front.py` (panel|knob), then `assets.py RENDERDIR ../../res/gui` (also writes `src/Keys.h`). `pip install bpy scipy`, about 60 minutes on two cores (100 %, 72 samples; knob 40).
- A part of the front alone: `front.py OUT 100 72 panel X Y W H NAME`, pasted into `panel.jpg` (a minute instead of an hour).
- The layout stands twice: front.py and src/PluginEditor.cpp. `Case` mixes three pictures per key and lights the chosen instrument by `who0..2.png`; fingerings in `Case::fingers`.

## Learned
- 1.0 scratched: one solo note was up to 11 dB over the limiter, and the limiter's gain trembled with every wave (10 % distortion). `Guard` in `dsp/room.h` follows the loudest peak of the last 40-80 ms; solo level .30 (ENSEMBLE has its own levels, the line above the choir). A peak below 1 proves nothing: measure the level BEFORE the guard. Tests: "the guard stands still", "at full breath".
- Up to 1.2 chords were squeezed by 3-10 dB (heard as pumping, most with much ROOM). Levels in `controls()`: six keys have to pass the guards nearly untouched; `passed()` and the test "a chord of six" watch it.
- Up to 1.3 the window crawled under Windows while seeds flew: an image of `SoftwareImageType` is uploaded to the graphics card again EVERY time it is drawn, and `drawImageTransformed(.., true)` makes a clip layer per call. Finished pictures go through `pics::finished()`, the case is drawn in tiles, shadows are pictures. `tick()` alone says nothing: `tools/paint_bench.cpp` measures the drawing, the workflow "paint time" does it on Windows.

## New in 1.4 (drawing: 64-124 ms a picture before, 5-13 ms now, measured on Windows)
- TAPE (`dsp/tape.h`, from HEILIGS BLECHLE): .4 in INIT, ENSEMBLE, BASSOON; 0 in DEEP CHOIR (its sound never changes) and in projects from before.
- SAG (OFF/LIGHT/MEDIUM/HEAVY) and CL in both engines (`heavy`, `wait`, `rise`, `cut` in `alive.h` / `engine.h`): MEDIUM and on in INIT, ENSEMBLE, BASSOON; off in DEEP CHOIR and in projects and sounds from before (`addedLater`). Off is bit for bit the old sound. A key let go early still speaks (`owe`). Part of the sound, not remembered on the computer.
- MIXER of the ENSEMBLE: `Case::mixer`, three rendered portraits (`winds.py hero`; cut-outs of the case were rejected as pixelated), `Fader`; gains per group in `render()`. Pictures: `front.py mixer|cap`, `parts.py`.
- Portraits, TAPE, mixer, SAG and CL are approved.

## New, waiting for the ear (branch `feature/ensemble-woods`, PR #8, labels test + hold)
- Who plays: `woodlow` / `woodmid` / `woodtop` (chosen on the name plate under each fader, `Case::plate`, `woods()`); low = DEEP CHOIR's tubes or one of the eight (`deep`). A project without them gets the flutes of 1.4. Portraits: `winds.py ... hero NAME`, one per instrument (DEEP CHOIR and contrabass share one).
- Seats (`Seats`, `chair()` in `dsp/room.h`, `seat()` in the processor): a line keeps one chair, chords fill the others. The jumping came as much from the near walls (`SIDE`) and the deep part of the reverb in `alive.h`: both kept near the middle now, the mono sum is unchanged. DEEP CHOIR is bit for bit as in 1.4 (fingerprint 8ed6d6c8cb4a2a77 in the test's output, same machine).
- PR #7 (`feature/ensemble-cast`) is the same wish, built at the same time in another chat: only ONE of the two may be merged, close the other.
- Words: homepage branch `pustekuchen-woods` (merge it with the release; new pictures of the mixer for manual and card).

## Open
- 1.4 is out and complete (24.12.2026: Windows, Mac, Linux, card with the new picture, manual, Discord). Changes on a new branch from `main`, notes under `## Unreleased`.
- Homepage issue #355 (seeds slowed the window, reported from Linux): fixed in 1.4, waits for the answer of the user. Belongs to the bug chat.
- CPU round (homepage `tools/cpu/STATUS.md`): this plugin is still "open" there, listed with v1.3; 1.4 already draws much faster, so measure before changing anything.
- After a change of the panel: new pictures for the manual and the card (homepage, `tools/manuals/crops/pustekuchen.json`).
- Not checked by hand: a real MPE keyboard, a DAW, Mac.
