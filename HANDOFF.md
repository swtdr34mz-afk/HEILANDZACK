# HANDOFF - HEILANDZACK (pipe organ, all computed, no samples)

**State 23.12.2026:** engine with six sounds, panel designed and rendered (docs/panel.jpg, docs/panel-idle.jpg). No plugin yet.
**Listening round 1:** WARM approved, never change it. CHORALE approved. FULL "like an organ in a church, cool". ANGELS too much of a synthesizer, DEEP rumbled: both rebuilt. New: BREATH, between WARM and PUSTEKUCHEN's ENSEMBLE, slow deep chords with audible air. Round 2: too much air, top notes stressful; wanted: a bass like a carpet (even, organic, warm, round, closed), realistic, mix-ready. Round 3 rejected completely (bass too quiet, grinding, dull, badly balanced): the computed nave piled everything up at 130..300 Hz, the real bass (60..130 Hz) was 5 dB below WARM, close low thirds in the examples, pipes tuned too equally. Round 4 sent: BREATH on WARM's foundation and in WARM's church, versions A and B (B: pedal gains 1.85 / .74 / .36).
**Next:** answers on round 2 and the look, which sounds stay (the panel has five drawstops, there are six sounds), then the plugin (base: PUSTEKUCHEN).

**Decided:** as simple as NACHTEULE / PUSTEKUCHEN / FLUEGELSCHLAG: one sound, few knobs, no console full of stops. Name fixed. No name of a real organ builder in the plugin or on the homepage. Stop list as inspiration: a South German organ, baroque and romantic, 2 manuals, 32 stops.

**Code:** `dsp/organ.h` (Pipe, bellows, Church, Organ), `dsp/sounds.h` (registrations), `dsp/pipes.inc` generated: `tools/measure.py RECORDINGS m.json`, `tools/table.py m.json`. Examples: `g++ -std=c++17 -O3 -march=x86-64-v3 -ffast-math -fno-finite-math-only tools/render.cpp -o render`, `python3 tools/demos.py ./render out`.
- The pedal plays the lowest held key by itself (up to D4). Sustain pedal works. The wind sags when many pipes speak.
- Single pipes compared with the recordings: build-up and overtones mostly within a few dB (trumpet less exact).

- `Sound::noble` (BREATH .6): softer speech, calmer overtones, bass pipes voiced in the room (`voiceRoom`), gentle levelling of the bass only (`glue`). `Organ::nave = 1` switches on the computed nave (`tools/room.py`): rejected, off, do not bring it back without being asked.
- Air sits low as in real pipes (125..500 Hz) and falls towards the top. Air above 1 kHz is what sounded stressful.
- Targets that hold: 60..130 Hz carries most of the energy as in WARM; send listening examples as WAV (MP3 adds small noises to these pure tones); no close thirds below C4 in the examples.
- Before calling a sound finished compare its balance with WARM and with PUSTEKUCHEN's ENSEMBLE on the same music: BREATH lies between them.
- Nothing below 30 Hz speaks, a high-pass at 27 Hz stands behind the church.

**Open:** output level (raw peaks up to 4.9, needs a fixed gain and the Guard from PUSTEKUCHEN), swell and tremulant are in the engine but not heard yet, trumpet, 44.1/96 kHz tests, share-alike licence of `pipes.inc` against the plugin's licence.

## Klang Runde 6 (23.12.2026)
- Urteil zu Runde 5: BREATH "wahnsinnig gut", nur die tiefsten Tasten (B, C) viel zu laut mit zu viel Wind. Behoben: Ton und Wind je Basstaste getrennt abgestimmt (`BASS_DB`, `WIND_K` in `dsp/bass.inc`), unter E sanft leiser. F bis D ist abgenommen, dort nichts aendern.
- `tools/bass.py BUILDSKRIPT RENDER` nach jeder Aenderung an BREATH neu laufen lassen (Buildskript: g++ -std=c++17 -O3 -march=x86-64-v3 -ffast-math -fno-finite-math-only tools/render.cpp -o RENDER).
- BREATH: stehender Raum (`Church::still`), jede Pfeife im Raum abgestimmt (`Church::answer`), gleiche Tonhoehen im Gleichklang, Pedal wartet auf die Haende (`walk`), Rohr aus PUSTEKUCHEN im Bass (`dsp/wind/`).
- WIND-Regler ist in der Engine (`Organ::windKnob`, 0..2, 1 = wie abgestimmt); BASS-Regler fehlt noch.
- WARM unveraendert.

## Panel
- `tools/design/prospect.py OUT 100 56 night`, `... 100 40 speak` (window; 13 and 10 minutes on two cores), `front.py OUT 100 44 panel`, `100 40 stop`, `100 40 knob` (all 96 turns still to render), `preview.py` puts them together (stills, clip). `pip install bpy OpenEXR opencv-python-headless`. Finished renders: `res/design/`.
- One pipe per key C2..C7 (C side left, C sharp side right, lowest C in the middle); lower and higher keys light the same note inside that range.
- picture = film(bloom(night + speak * weight of each column)), linear light, `grade.py`. In the plugin: only repaint columns whose light changes; candles flicker slowly and small. `prospect.json`: where pipes, mouths, candles and star are (window units 1400 x 576).
- Layout: 13 columns, `PX(i) = 50 + 1400/13 * (i + .5)`, y 818. Five drawstops (WARM CHORALE ANGELS DEEP FULL), then BASS SHINE WIND TREMULANT | MIX SIZE | SWELL VOLUME.
- Ideas: the bell star over the middle tower turns while ANGELS plays.
