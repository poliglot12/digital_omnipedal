// CHORUS  -  modulated delay (FIR, two voices)
//
//      D_k[n] = D0 + A sin(w0 n + theta_k),   theta_1 = 0, theta_2 = pi
//
//      y[n] = ( x[n] + g x[n - D_1[n]] + g x[n - D_2[n]] ) / (1 + 2g)
//
// Each voice is a copy of the input delayed by ~20 ms (too long to be
// heard as a comb filter, too short to be heard as an echo). Slowly
// varying the delay changes the pitch slightly (Doppler effect), so
// the copies sound like several slightly detuned players -> "thick".
//
// No feedback: this is a time-varying FIR system, always stable.
// D[n] is not an integer, so x[n - D] is read with linear
// interpolation (fractional delay).
//
// Knob 1: rate  f0 = 0.1..3 Hz
// Knob 2: depth A  = 0..7 ms

#include "Chorus.h"

namespace fx {

namespace {
constexpr float kBaseDelayMs = 20.0f;   // D0
constexpr float kMaxDepthMs  = 7.0f;
constexpr float kMinRateHz   = 0.1f;
constexpr float kMaxRateHz   = 3.0f;
constexpr float kVoiceGain   = 0.7f;    // g

constexpr uint32_t kBufferLength =
    (uint32_t)dsp::msToSamples(kBaseDelayMs + kMaxDepthMs) + 4;

DMAMEM float buffer[kBufferLength];
}  // namespace

Chorus::Chorus()
    : Effect("CHORUS"),
      line_(buffer, kBufferLength) {}

void Chorus::reset() {
    line_.clear();
    lfo1_.reset(0.0f);
    lfo2_.reset(0.5f);  // second voice 180 degrees out of phase
}

void Chorus::setControls(float p1, float p2) {
    rateHz_  = dsp::expMap(p1, kMinRateHz, kMaxRateHz);
    depthMs_ = p2 * kMaxDepthMs;
    lfo1_.setFrequency(rateHz_);
    lfo2_.setFrequency(rateHz_);
}

float Chorus::process(float x) {
    float D0 = dsp::msToSamples(kBaseDelayMs);
    float A  = dsp::msToSamples(depthMs_);

    float D1 = D0 + A * lfo1_.next();
    float D2 = D0 + A * lfo2_.next();

    float v1 = line_.readFractional(D1);  // x[n - D1[n]]
    float v2 = line_.readFractional(D2);  // x[n - D2[n]]
    line_.write(x);                       // store x[n]

    return (x + kVoiceGain * (v1 + v2)) / (1.0f + 2.0f * kVoiceGain);
}

void Chorus::printControl(int index, Print& out) const {
    if (index == 0) {
        out.print(rateHz_, 2);
        out.print("Hz");
    } else {
        out.print("DEP ");
        out.print(depthMs_, 1);
        out.print("ms");
    }
}

}  // namespace fx
