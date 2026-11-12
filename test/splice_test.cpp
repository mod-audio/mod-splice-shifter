// Offline checks for the Splice Shifter, run on the build machine:
// `make check` at the top of the repo. Engine checks plus one pass through the
// LV2 binary (dlopen) to check the wrapper.
#include <dlfcn.h>
#include <lv2/lv2plug.in/ns/lv2core/lv2.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>

#include "SpliceEngine.h"

static const double kRate = 48000.0;
static int failures = 0;
#define CHECK(cond, ...)                         \
  do {                                           \
    if (!(cond)) {                               \
      ++failures;                                \
      std::printf("  FAIL: " __VA_ARGS__);       \
      std::printf("\n");                         \
    }                                            \
  } while (0)

static std::vector<float> sine(double hz, double seconds, float amp = 0.25f) {
  std::vector<float> v(static_cast<size_t>(seconds * kRate));
  for (size_t i = 0; i < v.size(); ++i) v[i] = amp * static_cast<float>(std::sin(2.0 * M_PI * hz * i / kRate));
  return v;
}

static std::vector<float> runEngine(const std::vector<float>& in, SpliceEngine::Params p, int block,
                                    double* worstBlockUs = nullptr) {
  SpliceEngine e;
  e.setParams(p);
  e.prepare(kRate);
  e.setEnabled(true);
  std::vector<float> out = in;
  double worst = 0.0;
  for (size_t pos = 0; pos < out.size(); pos += block) {
    const int n = static_cast<int>(std::min<size_t>(block, out.size() - pos));
    float* ch[1] = {out.data() + pos};
    const auto t0 = std::chrono::steady_clock::now();
    e.setParams(p);
    e.process(ch, 1, n);
    const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
    if (us > worst) worst = us;
  }
  if (worstBlockUs) *worstBlockUs = worst;
  return out;
}

struct Tone {
  double hz, amp, spurDb;
};

// Strongest tone within +-80 cents of `expect` over the last second (Hann
// window, 0.25-cent grid), and everything else relative to it.
static Tone analyse(const std::vector<float>& x, double expect) {
  const size_t n = static_cast<size_t>(kRate);
  const float* s = x.data() + (x.size() - n);
  std::vector<double> w(n);
  double wsum = 0.0, total = 0.0;
  for (size_t i = 0; i < n; ++i) {
    w[i] = 0.5 - 0.5 * std::cos(2.0 * M_PI * i / (n - 1));
    wsum += w[i];
    total += static_cast<double>(s[i]) * s[i];
  }
  total /= n;
  Tone best{expect, 0.0, 0.0};
  for (double c = -80.0; c <= 80.0; c += 0.25) {
    const double f = expect * std::pow(2.0, c / 1200.0);
    double re = 0.0, im = 0.0;
    const double dw = 2.0 * M_PI * f / kRate;
    for (size_t i = 0; i < n; i += 1) {
      re += w[i] * s[i] * std::cos(dw * i);
      im -= w[i] * s[i] * std::sin(dw * i);
    }
    const double a = 2.0 * std::sqrt(re * re + im * im) / wsum;
    if (a > best.amp) best = Tone{f, a, 0.0};
  }
  const double tone = best.amp * best.amp / 2.0;
  best.spurDb = 10.0 * std::log10(std::max(1e-12, total - tone) / std::max(1e-12, tone));
  return best;
}

static void pitchTable(SpliceEngine::Window w, const char* label) {
  std::printf("\n== single notes, %s buffer: cents error / level dB / everything-else dB ==\n", label);
  const double notes[] = {41.20, 82.41, 110.0, 329.63, 440.0};
  const char* names[] = {"E1", "E2", "A2", "E4", "A4"};
  const int shifts[] = {-24, -12, -5, -2, 2, 7, 12, 24};
  std::printf("  st  ");
  for (const char* nm : names) std::printf("| %-20s", nm);
  std::printf("\n");
  for (int st : shifts) {
    std::printf("  %+3d ", st);
    for (int k = 0; k < 5; ++k) {
      const double outHz = notes[k] * std::pow(2.0, st / 12.0);
      if (outHz > 20000.0) { std::printf("| %-20s", "-"); continue; }
      SpliceEngine::Params p;
      p.semitones = static_cast<float>(st);
      p.window = w;
      const auto in = sine(notes[k], 3.0);
      const auto out = runEngine(in, p, 128);
      const Tone t = analyse(out, outHz);
      const double cents = 1200.0 * std::log2(t.hz / outHz);
      const double levelDb = 20.0 * std::log10(t.amp / 0.25);
      std::printf("| %+6.1f %+5.1f %+6.1f  ", cents, levelDb, t.spurDb);
      // A tone on the bass notes needs the 30 ms buffer or more (an E1 period
      // is 24 ms), so the 20 ms buffer is only held to guitar notes.
      const bool judged = !(w == SpliceEngine::Window::ms20 && k == 0);
      if (judged) {
        CHECK(std::fabs(cents) < 5.0, "%s %+d st: %.1f cents", names[k], st, cents);
        CHECK(std::fabs(levelDb) < 3.0, "%s %+d st: level %.1f dB", names[k], st, levelDb);
      }
    }
    std::printf("\n");
  }
}

static void blockInvariance() {
  std::printf("\n== block size: output identical for 1/16/64/100/128/256/1024 ==\n");
  std::mt19937 rng(7);
  std::normal_distribution<float> nd(0.0f, 0.05f);
  auto in = sine(110.0, 2.0);
  const auto chord = sine(138.6, 2.0);
  for (size_t i = 0; i < in.size(); ++i) in[i] += chord[i] + nd(rng) * (i % 9600 < 200 ? 4.0f : 0.1f);
  for (int st : {-12, -3, 5, 12}) {
    SpliceEngine::Params p;
    p.semitones = static_cast<float>(st);
    const auto ref = runEngine(in, p, 128);
    for (int b : {1, 16, 64, 100, 256, 1024}) {
      const auto o = runEngine(in, p, b);
      CHECK(std::memcmp(o.data(), ref.data(), ref.size() * sizeof(float)) == 0, "%+d st: block %d differs", st, b);
    }
  }
  std::printf("  done\n");
}

static void dryAlignment() {
  std::printf("\n== Mix 0 = the input delayed by the 2 ms floor (after the power blend) ==\n");
  SpliceEngine::Params p;
  p.semitones = -5.0f;
  p.mix = 0.0f;
  const auto in = sine(220.0, 1.0);
  const auto out = runEngine(in, p, 128);
  const int d = SpliceEngine::minDelaySamples(kRate);
  double err = 0.0;
  for (size_t i = 9600; i < in.size(); ++i) err = std::max(err, static_cast<double>(std::fabs(out[i] - in[i - d])));
  std::printf("  max |out - in(t - %d)| = %.2e\n", d, err);
  CHECK(err < 1e-5, "mix 0 not the delayed dry");
}

static void robustness(double* worstUs) {
  std::printf("\n== white noise, silence, full-scale square; every buffer and +-24 ==\n");
  std::mt19937 rng(1);
  std::uniform_real_distribution<float> ud(-1.0f, 1.0f);
  std::vector<float> in(static_cast<size_t>(4.0 * kRate));
  for (size_t i = 0; i < in.size(); ++i) {
    const double t = i / kRate;
    in[i] = t < 1.0 ? ud(rng) : t < 2.0 ? 0.0f : t < 3.0 ? ((i / 200) % 2 ? 1.0f : -1.0f) : 0.3f * ud(rng);
  }
  double worst = 0.0;
  for (int w = 0; w < SpliceEngine::kNumWindows; ++w)
    for (int st : {-24, -12, -1, 0, 1, 12, 24}) {
      SpliceEngine::Params p;
      p.semitones = static_cast<float>(st);
      p.window = SpliceEngine::windowFromIndex(w);
      p.tonalityHz = (st % 2) ? 3000.0f : 0.0f;
      double us = 0.0;
      const auto o = runEngine(in, p, 128, &us);
      worst = std::max(worst, us);
      bool finite = true;
      float peak = 0.0f;
      for (float v : o) {
        finite = finite && std::isfinite(v);
        peak = std::max(peak, std::fabs(v));
      }
      CHECK(finite, "window %d %+d st: non-finite output", w, st);
      CHECK(peak < 4.0f, "window %d %+d st: peak %.2f", w, st, peak);
    }
  *worstUs = worst;
  std::printf("  done\n");
}

static void sweep() {
  std::printf("\n== knob sweep (Step off) -24..+24 and back over 4 s, then a Window change mid-note ==\n");
  auto in = sine(196.0, 6.0);
  SpliceEngine e;
  SpliceEngine::Params p;
  e.prepare(kRate);
  e.setEnabled(true);
  bool finite = true;
  float peak = 0.0f;
  for (size_t pos = 0; pos < in.size(); pos += 128) {
    const double t = pos / kRate;
    p.semitones = static_cast<float>(t < 4.0 ? 24.0 * std::sin(2.0 * M_PI * t / 4.0) : -7.0);
    p.window = t < 5.0 ? SpliceEngine::Window::ms30 : SpliceEngine::Window::ms60;
    e.setParams(p);
    float* ch[1] = {in.data() + pos};
    e.process(ch, 1, 128);
    for (int i = 0; i < 128; ++i) {
      finite = finite && std::isfinite(in[pos + i]);
      peak = std::max(peak, std::fabs(in[pos + i]));
    }
  }
  std::printf("  peak %.3f (input 0.25)\n", peak);
  CHECK(finite && peak < 1.0f, "sweep: finite %d peak %.2f", finite, peak);
}

static void lv2Binary(const char* path) {
  std::printf("\n== LV2 binary %s ==\n", path);
  void* lib = dlopen(path, RTLD_NOW | RTLD_LOCAL);
  CHECK(lib, "dlopen: %s", dlerror());
  if (!lib) return;
  auto fn = reinterpret_cast<const LV2_Descriptor* (*)(uint32_t)>(dlsym(lib, "lv2_descriptor"));
  const LV2_Descriptor* d = fn ? fn(0) : nullptr;
  CHECK(d && std::strcmp(d->URI, EXPECTED_URI) == 0, "descriptor");
  if (!d) return;
  const LV2_Feature* features[] = {nullptr};
  LV2_Handle h = d->instantiate(d, kRate, "", features);
  float semis = -12.0f, step = 1.0f, buffer = 1.0f, tonality = 20000.0f, mix = 100.0f, latency = -1.0f;
  std::vector<float> in = sine(220.0, 3.0), out(in.size());
  d->connect_port(h, 0, nullptr);
  d->connect_port(h, 1, nullptr);
  d->connect_port(h, 2, &semis);
  d->connect_port(h, 3, &step);
  d->connect_port(h, 4, &buffer);
  d->connect_port(h, 5, &tonality);
  d->connect_port(h, 6, &mix);
  d->connect_port(h, 7, &latency);
  d->activate(h);
  for (size_t pos = 0; pos < in.size(); pos += 128) {
    d->connect_port(h, 0, in.data() + pos);
    d->connect_port(h, 1, out.data() + pos);
    d->run(h, 128);
  }
  const Tone t = analyse(out, 110.0);
  std::printf("  220 Hz at -12 st -> %.2f Hz, level %+.1f dB, everything else %.1f dB, latency port %.0f samples\n",
              t.hz, 20.0 * std::log10(t.amp / 0.25), t.spurDb, latency);
  CHECK(std::fabs(1200.0 * std::log2(t.hz / 110.0)) < 5.0, "lv2: pitch");
  CHECK(latency == SpliceEngine::latencySamples(SpliceEngine::Window::ms30, kRate), "lv2: latency port");
  // Step on: 11.6 must play as 12; in place (in == out) must work too.
  semis = -11.6f;
  std::vector<float> io = sine(220.0, 3.0);
  d->activate(h);
  for (size_t pos = 0; pos < io.size(); pos += 128) {
    d->connect_port(h, 0, io.data() + pos);
    d->connect_port(h, 1, io.data() + pos);
    d->run(h, 128);
  }
  const Tone t2 = analyse(io, 110.0);
  std::printf("  Step on, -11.6 in place -> %.2f Hz\n", t2.hz);
  CHECK(std::fabs(1200.0 * std::log2(t2.hz / 110.0)) < 5.0, "lv2: step rounding / in place");
  d->cleanup(h);
  dlclose(lib);
}

int main(int argc, char** argv) {
  pitchTable(SpliceEngine::Window::ms30, "30 ms (default)");
  pitchTable(SpliceEngine::Window::ms20, "20 ms (guitar)");
  blockInvariance();
  dryAlignment();
  sweep();
  double worstUs = 0.0;
  robustness(&worstUs);
  std::printf("\n== this machine: worst 128-sample block %.1f us (budget 2667 us) ==\n", worstUs);
  if (argc > 1) lv2Binary(argv[1]);
  std::printf("\n%s (%d failures)\n", failures ? "FAILED" : "ALL PASS", failures);
  return failures ? 1 : 0;
}
