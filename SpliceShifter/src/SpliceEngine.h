/*
 * Splice Shifter engine: a correlation-spliced delay-line pitch shifter.
 *
 * Ported from TONE3000's tone3000-plugin, plugin/include/PitchShift.h and
 * plugin/src/PitchShift.cpp (https://github.com/tone-3000/tone3000-plugin,
 * commit 1bbb21b), MIT licence, notice below and in ttl/LICENSE-TONE3000.
 * Changes in the port: the JUCE helpers it used (LinearSmoothedValue,
 * LinkwitzRileyFilter, AudioBuffer, jlimit) are replaced by small equivalents
 * in SpliceEngine.cpp; process() takes plain channel pointers; the power fade
 * is kept (instantiate starts it enabled). Every tuning constant is the
 * original's. Design and measurements: the original's plugin/docs/pitch-shift.md.
 * MOD changes, all marked "MOD port" in SpliceEngine.cpp:
 * - lag search: the coarse pass runs on a quarter-rate copy of the control
 *   signal and the three best coarse candidates are refined at full rate
 *   (the full-rate coarse pass put 2-3.8 ms into single 128-frame blocks on
 *   the Dwarf);
 * - fix 1: the onset detector scans its 1 ms history once per cell instead
 *   of every sample (same output; most of the base cost on the Duo);
 * - fix 2: a drift search starts up to 16 ms early (never less than the
 *   original 4 ms) with the same landing range, scores candidates from the
 *   deep end and waits for those whose audio has not arrived yet, and its
 *   refine pass is spread with it (lower worst-case blocks);
 * - Params::spread selects fix 2 (true, "Spread") or the fix 1 search
 *   ("Classic") at run time; Classic is bit-identical to fix 1, Spread to
 *   fix 2. A pending search finishes in the mode it started in.
 *
 * MIT License
 *
 * Copyright (c) 2026 TONE3000.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <memory>

/**
 * Shifts up to kMaxChannels by -24..+24 semitones (continuous). One read tap
 * drifts through a ring buffer at the pitch ratio; when it reaches the end
 * of the buffer (the Window) it jumps to where the recent waveform matches
 * best (normalised cross-correlation) and crossfades. A pick attack re-syncs
 * the tap to the front of the buffer, so attacks arrive a few ms late
 * whatever the drift. Reported latency: the tap's mean delay,
 * (2 ms + window) / 2. process() never allocates.
 */
class SpliceEngine {
public:
  static constexpr int kMaxChannels = 2;
  static constexpr int kSemitoneRange = 24;
  static constexpr float kTonalityMinHz = 1000.0f;
  static constexpr float kTonalityOffHz = 20000.0f;

  enum class Window { ms20, ms30, ms40, ms60 };
  static constexpr int kNumWindows = 4;
  static int windowMs(Window w) {
    static const int ms[kNumWindows] = {20, 30, 40, 60};
    return ms[static_cast<int>(w)];
  }
  static constexpr Window kDefaultWindow = Window::ms30;
  static constexpr double kMinDelayMs = 2.0;
  static Window windowFromIndex(int index) {
    return static_cast<Window>(index < 0 ? 0 : index > kNumWindows - 1 ? kNumWindows - 1 : index);
  }

  struct Params {
    float semitones = 0.0f;
    float tonalityHz = 0.0f;  // 0: off (a pure shift)
    Window window = kDefaultWindow;
    float mix = 1.0f;         // 0 dry (held by the floor) .. 1 shifted
    bool spread = true;       // splice search: true Spread (fix 2), false Classic (fix 1)
  };

  SpliceEngine();
  ~SpliceEngine();

  /** Not real-time: sizes the rings for the largest window at this rate. */
  void prepare(double sampleRate);
  void setEnabled(bool on);
  bool isRunning() const;
  /** Audio thread, once per block. */
  void setParams(const Params& p);
  /** Audio thread. In place, numChannels <= kMaxChannels. */
  void process(float* const* channels, int numChannels, int numSamples);

  int latencySamples() const;
  static int latencySamples(Window w, double sampleRate) {
    return (minDelaySamples(sampleRate) + windowSamples(w, sampleRate)) / 2;
  }
  static int minDelaySamples(double sampleRate) { return static_cast<int>(sampleRate * kMinDelayMs * 0.001); }
  static int windowSamples(Window w, double sampleRate) {
    return static_cast<int>(sampleRate * windowMs(w) * 0.001);
  }

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
