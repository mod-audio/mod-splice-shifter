// Splice Shifter: LV2 wrapper around SpliceEngine (mono in, mono out).
#include <lv2/lv2plug.in/ns/lv2core/lv2.h>

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>

#include "SpliceEngine.h"

#define PLUGIN_URI "http://moddevices.com/plugins/mod-devel/SpliceShifter"

namespace {

enum Port { IN = 0, OUT, SEMITONES, STEP, BUFFER, TONALITY, MIX, LATENCY, SEARCH, PORT_COUNT };

struct Plugin {
  SpliceEngine engine;
  double rate = 48000.0;
  const float* ports[PORT_COUNT] = {};
  float* in = nullptr;
  float* out = nullptr;
  float* latency = nullptr;
};

LV2_Handle instantiate(const LV2_Descriptor*, double rate, const char*, const LV2_Feature* const*) {
  Plugin* p = new (std::nothrow) Plugin;
  if (!p) return nullptr;
  p->rate = rate;
  p->engine.prepare(rate);  // allocates the rings: not real-time, done once here
  return p;
}

void connect_port(LV2_Handle h, uint32_t port, void* data) {
  Plugin* p = static_cast<Plugin*>(h);
  switch (port) {
    case IN: p->in = static_cast<float*>(data); break;
    case OUT: p->out = static_cast<float*>(data); break;
    case LATENCY: p->latency = static_cast<float*>(data); break;
    default:
      if (port < PORT_COUNT) p->ports[port] = static_cast<const float*>(data);
  }
}

float ctl(const Plugin* p, Port port, float fallback) { return p->ports[port] ? *p->ports[port] : fallback; }

SpliceEngine::Params readParams(const Plugin* p) {
  SpliceEngine::Params q;
  float st = ctl(p, SEMITONES, 0.0f);
  st = std::fmax(-SpliceEngine::kSemitoneRange, std::fmin(SpliceEngine::kSemitoneRange, st));
  if (ctl(p, STEP, 1.0f) > 0.5f) st = std::round(st);
  q.semitones = st;
  const float hz = ctl(p, TONALITY, SpliceEngine::kTonalityOffHz);
  q.tonalityHz = hz < SpliceEngine::kTonalityOffHz ? hz : 0.0f;
  q.window = SpliceEngine::windowFromIndex(static_cast<int>(std::lround(ctl(p, BUFFER, 1.0f))));
  q.mix = std::fmax(0.0f, std::fmin(1.0f, ctl(p, MIX, 100.0f) * 0.01f));
  q.spread = ctl(p, SEARCH, 1.0f) > 0.5f;  // 1 Spread (default), 0 Classic
  return q;
}

void activate(LV2_Handle h) {
  Plugin* p = static_cast<Plugin*>(h);
  // Fresh start: rings cleared, tap at the floor, blends in once primed.
  p->engine.setEnabled(false);
  p->engine.setParams(readParams(p));
  p->engine.prepare(p->rate);
  p->engine.setEnabled(true);
}

void run(LV2_Handle h, uint32_t n) {
  Plugin* p = static_cast<Plugin*>(h);
  if (!p->in || !p->out) return;
  if (p->out != p->in) std::memcpy(p->out, p->in, sizeof(float) * n);
  const SpliceEngine::Params q = readParams(p);
  p->engine.setParams(q);
  if (p->latency) p->latency[0] = static_cast<float>(SpliceEngine::latencySamples(q.window, p->rate));
  float* chans[1] = {p->out};
  p->engine.process(chans, 1, static_cast<int>(n));
}

void cleanup(LV2_Handle h) { delete static_cast<Plugin*>(h); }

const LV2_Descriptor descriptor = {PLUGIN_URI, instantiate, connect_port, activate, run, nullptr, cleanup, nullptr};

}  // namespace

extern "C" LV2_SYMBOL_EXPORT const LV2_Descriptor* lv2_descriptor(uint32_t index) {
  return index == 0 ? &descriptor : nullptr;
}
