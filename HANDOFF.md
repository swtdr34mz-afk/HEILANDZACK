# HANDOFF - HEILANDZACK (pipe organ, all computed, no samples)

**State 23.12.2026:** engine and five sounds, listening round 1 sent. No plugin and no panel yet.
**Next:** answer to round 1, then the plugin (base: PUSTEKUCHEN), then the panel.

**Decided:** as simple as NACHTEULE / PUSTEKUCHEN / FLUEGELSCHLAG: one sound, few knobs, no console full of stops. Name fixed. No name of a real organ builder in the plugin or on the homepage. Stop list as inspiration: a South German organ, baroque and romantic, 2 manuals, 32 stops.

**Code:** `dsp/organ.h` (Pipe, bellows, Church, Organ), `dsp/sounds.h` (registrations), `dsp/pipes.inc` generated: `tools/measure.py RECORDINGS m.json`, `tools/table.py m.json`. Examples: `g++ -std=c++17 -O3 -march=x86-64-v3 -ffast-math -fno-finite-math-only tools/render.cpp -o render`, `python3 tools/demos.py ./render out`.
- The pedal plays the lowest held key by itself (up to D4). Sustain pedal works. The wind sags when many pipes speak.
- Single pipes compared with the recordings: build-up and overtones mostly within a few dB (trumpet less exact).

**Open:** output level (raw peaks up to 4.7, needs a fixed gain and the Guard from PUSTEKUCHEN), swell and tremulant are in the engine but not heard yet, trumpet, 44.1/96 kHz tests, share-alike licence of `pipes.inc` against the plugin's licence.
