# T3K Splice Shifter

A low-latency pitch shifter for guitar and bass as an LV2 plugin for MOD devices: -24 to +24 semitones, stepped
(transpose) or continuous (whammy), Buffer 20/30/40/60 ms, Tonality and Mix. Reported latency (2 ms + buffer) / 2,
16 ms at the default 30 ms buffer; pick attacks arrive a few ms late whatever the setting.

The engine is the pitch shifter of [TONE3000's plugin](https://github.com/tone-3000/tone3000-plugin)
(`plugin/src/PitchShift.cpp`, commit `1bbb21b`, MIT): a delay line whose read tap drifts at the pitch ratio and,
at the end of the buffer, jumps to where the waveform matches best (normalised cross-correlation) with a crossfade;
pick attacks re-sync the tap to the front of the buffer. Their `plugin/docs/pitch-shift.md` documents the research
and the measurements behind it. This repository ports it to LV2 without JUCE and makes it cheaper to run on MOD
hardware.

## Splice search: Spread or Classic

One plugin, URI `http://moddevices.com/plugins/mod-devel/SpliceShifter`, bundle `mod-spliceshifter.lv2`. The
**Splice search** control (symbol `Search`) chooses how the next splice point is found:

| Search | What it is |
| --- | --- |
| Spread (default) | each splice search starts up to 16 ms early, with the same landing range, so its work is spread thinner (was the `SpliceShifterFix2` variant) |
| Classic | the search starts 4 ms early, the refine runs at once (was `SpliceShifterFix1`, itself bit-identical to the first port) |

Both share the MOD changes to the port: the lag search's coarse pass runs on a quarter-rate signal with the three
best candidates refined at full rate, and the attack detector scans its history once per millisecond. A switch takes
effect from the next splice: a search already running finishes in the mode it started in.

Offline, Classic is bit-identical to the old Fix1 build and Spread to the old Fix2 build (same inputs through both
binaries, 192 cases each), and the two match each other within 0.4 dB on fast note and chord changes and on the
steady-note pitch tables. Release 0.2 is a calibration beta: both searches are in so they can be compared by ear.

Measured on a MOD Duo at 128 frames with the separate variant builds (`rt_check`, budget 2.67 ms per block; plucked
notes and chords, shifts -12/-5/+7/+12):

| | average | 99th percentile, 30 ms buffer | 99th percentile, 60 ms buffer |
| --- | --- | --- | --- |
| first port | 1.0-1.2 ms | 2.1-2.4 ms | 3.0 ms (overruns) |
| Classic | 0.3-0.5 ms | 1.7-2.0 ms | 2.4-2.6 ms |
| Spread | 0.3 ms | 0.8-0.9 ms | 1.6-1.8 ms |

The three variant directories of the first publication are in commit `4b1f7b0`.

## Build

- MOD Cloud Builder (<https://builder.mod.audio/buildroot>): upload `cloud-builder/mod-spliceshifter.mk`.
- mod-plugin-builder: the same `.mk` files work as packages.
- Locally: `make` (top or `SpliceShifter/`), `make install INSTALL_PATH=...`.
- Tests: `make check` runs `test/` in both Search modes, plus switching while playing (needs the LV2 headers, `LV2_INC=...`).

## Licence

MIT, see `LICENSE`; the TONE3000 notice also ships inside every bundle (`LICENSE-TONE3000`).
