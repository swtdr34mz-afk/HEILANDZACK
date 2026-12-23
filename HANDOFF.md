# HANDOFF - HEILANDZACK (pipe organ, all computed, no samples)

**State 23.12.2026:** engine and five sounds, listening round 1 sent. Panel designed and rendered (docs/panel.jpg, docs/panel-idle.jpg), sent for approval. No plugin yet.
**Next:** answers on sound and look, then the plugin (base: PUSTEKUCHEN).

**Decided:** as simple as NACHTEULE / PUSTEKUCHEN / FLUEGELSCHLAG: one sound, few knobs, no console full of stops. Name fixed. No name of a real organ builder in the plugin or on the homepage. Stop list as inspiration: a South German organ, baroque and romantic, 2 manuals, 32 stops.

**Code:** `dsp/organ.h` (Pipe, bellows, Church, Organ), `dsp/sounds.h` (registrations), `dsp/pipes.inc` generated: `tools/measure.py RECORDINGS m.json`, `tools/table.py m.json`. Examples: `g++ -std=c++17 -O3 -march=x86-64-v3 -ffast-math -fno-finite-math-only tools/render.cpp -o render`, `python3 tools/demos.py ./render out`.
- The pedal plays the lowest held key by itself (up to D4). Sustain pedal works. The wind sags when many pipes speak.
- Single pipes compared with the recordings: build-up and overtones mostly within a few dB (trumpet less exact).

**Open:** output level (raw peaks up to 4.7, needs a fixed gain and the Guard from PUSTEKUCHEN), swell and tremulant are in the engine but not heard yet, trumpet, 44.1/96 kHz tests, share-alike licence of `pipes.inc` against the plugin's licence.

## Panel
- `tools/design/prospect.py OUT 100 56 night`, `... 100 40 speak` (window; 13 and 10 minutes on two cores), `front.py OUT 100 44 panel`, `100 40 stop`, `100 40 knob` (all 96 turns still to render), `preview.py` puts them together (stills, clip). `pip install bpy OpenEXR opencv-python-headless`. Finished renders: `res/design/`.
- One pipe per key C2..C7 (C side left, C sharp side right, lowest C in the middle); lower and higher keys light the same note inside that range.
- picture = film(bloom(night + speak * weight of each column)), linear light, `grade.py`. In the plugin: only repaint columns whose light changes; candles flicker slowly and small. `prospect.json`: where pipes, mouths, candles and star are (window units 1400 x 576).
- Layout: 13 columns, `PX(i) = 50 + 1400/13 * (i + .5)`, y 818. Five drawstops (WARM CHORALE ANGELS DEEP FULL), then BASS SHINE WIND TREMULANT | MIX SIZE | SWELL VOLUME.
- Ideas: the bell star over the middle tower turns while ANGELS plays.
