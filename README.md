# Splice Shifter

A low-latency pitch shifter for guitar and bass as an LV2 plugin for MOD devices: -24 to +24 semitones, stepped
(transpose) or continuous (whammy), Buffer 20/30/40/60 ms, Tonality and Mix. Reported latency (2 ms + buffer) / 2,
16 ms at the default 30 ms buffer; pick attacks arrive a few ms late whatever the setting.

The engine is the pitch shifter of [TONE3000's plugin](https://github.com/tone-3000/tone3000-plugin)
(`plugin/src/PitchShift.cpp`, commit `1bbb21b`, MIT): a delay line whose read tap drifts at the pitch ratio and,
at the end of the buffer, jumps to where the waveform matches best (normalised cross-correlation) with a crossfade;
pick attacks re-sync the tap to the front of the buffer. Their `plugin/docs/pitch-shift.md` documents the research
and the measurements behind it. This repository ports it to LV2 without JUCE and makes it cheaper to run on MOD
hardware.

## Three variants, side by side

Each directory is a complete plugin with its own URI, so all three can be installed together and compared.

| Directory / bundle | URI (`http://moddevices.com/plugins/mod-devel/…`) | What it is |
| --- | --- | --- |
| `SpliceShifter/` / `mod-spliceshifter.lv2` | `SpliceShifter` | the port, with the lag search's coarse pass on a quarter-rate signal and the three best candidates refined at full rate |
| `SpliceShifterFix1/` / `mod-spliceshifter-fix1.lv2` | `SpliceShifterFix1` | + the attack detector scans its history once per millisecond instead of every sample: identical output |
| `SpliceShifterFix2/` / `mod-spliceshifter-fix2.lv2` | `SpliceShifterFix2` | + each splice search starts up to 16 ms early, with the same landing range, so its work is spread thinner |

Measured on a MOD Duo at 128 frames (`rt_check`, budget 2.67 ms per block; plucked notes and chords,
shifts -12/-5/+7/+12):

| | average | 99th percentile, 30 ms buffer | 99th percentile, 60 ms buffer |
| --- | --- | --- | --- |
| SpliceShifter | 1.0-1.2 ms | 2.1-2.4 ms | 3.0 ms (overruns) |
| SpliceShifterFix1 | 0.3-0.5 ms | 1.7-2.0 ms | 2.4-2.6 ms |
| SpliceShifterFix2 | 0.3 ms | 0.8-0.9 ms | 1.6-1.8 ms |

Offline, Fix1 is bit-identical to SpliceShifter; Fix2 matches them within 0.4 dB on fast note and chord changes and
on the steady-note pitch tables.

## Build

- MOD Cloud Builder (<https://builder.mod.audio/buildroot>): upload one of the `.mk` files in `cloud-builder/`.
- mod-plugin-builder: the same `.mk` files work as packages.
- Locally: `make` (any directory or the top), `make install INSTALL_PATH=...`.
- Tests: `make check` runs `test/` against every variant (needs the LV2 headers, `LV2_INC=...`).

## Licence

MIT, see `LICENSE`; the TONE3000 notice also ships inside every bundle (`LICENSE-TONE3000`).
