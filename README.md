# HEILANDZACK

A church organ without samples, as a free plugin (VST3, AU, LV2, standalone) for Windows, Mac and Linux. Five drawstops
(BREATH, WARM, CHORALE, DEEP, FULL), eight knobs, a church at night. Every pipe is calculated while you play, wind
included; the lowest key you hold plays the pedal by itself.

- Download: https://swtdr34mz-afk.github.io
- Build: `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release`
- Tests: `cmake -B build-tools -DHZ_TOOLS=ON && cmake --build build-tools --target hz_test`

## Where the pipes come from

The pipes were measured on these free recordings (only numbers are used, see `tools/measure.py`):

- Piteå School of Music organ: Lars Palo, Graham Goode, Panos Ghekas, CC BY-SA 2.5 (via the Fokker organ set for GrandOrgue)
- GrandOrgue demo set: recordings by Lars Palo, CC BY-SA 2.5 / GPL-2.0
- Huber organ extension, Deutsch Kaltenbrunn: sclause2412, CC BY-SA 4.0 (posaune)

`dsp/pipes.inc` keeps the share-alike licence of those recordings. `dsp/wind` is MPL-2.0, the plugin GPL-3.0-or-later.
