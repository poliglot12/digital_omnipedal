// DELAY  -  feedback echo (IIR comb filter)
//
//      w[n] = x[n] + g w[n-D]
//      y[n] = x[n] + m w[n-D]
//
//      H(z) = 1 + m z^-D / (1 - g z^-D)
//
// Impulse response: the dry impulse followed by echoes every D
// samples, each g times weaker:
//
//      h[n] = delta[n] + m * sum_{k>=0} g^k delta[n - (k+1)D]
//
// Poles at z^D = g  ->  |z| = g^(1/D) < 1, so stable for |g| < 1.
//
// Knob 1: delay time  D = 50..500 ms
// Knob 2: feedback    g = 0..0.85

#include "Delay.h"

namespace fx {

namespace {
constexpr float kMinMs       = 50.0f;
constexpr float kMaxMs       = 500.0f;
constexpr float kMaxFeedback = 0.85f;
constexpr float kMix         = 0.6f;   // m

constexpr uint32_t kBufferLength = (uint32_t)dsp::msToSamples(kMaxMs) + 4;

// 500 ms of audio (~88 KB) lives in the large OCRAM region
DMAMEM float buffer[kBufferLength];
}  // namespace

Delay::Delay()
    : Effect("DELAY"),
      line_(buffer, kBufferLength),
      delaySmoother_(80.0f) {}

void Delay::reset() {
    line_.clear();
    delaySmoother_.snap(targetSamples_);
}

void Delay::setControls(float p1, float p2) {
    delayMs_       = dsp::linMap(p1, kMinMs, kMaxMs);
    targetSamples_ = dsp::msToSamples(delayMs_);
    feedback_      = p2 * kMaxFeedback;
}

float Delay::process(float x) {
    // D is smoothed so turning the knob glides instead of clicking
    float D = delaySmoother_.process(targetSamples_);

    float wD = line_.readFractional(D);  // w[n-D]
    line_.write(x + feedback_ * wD);     // w[n]

    return x + kMix * wD;                // y[n]
}

void Delay::printControl(int index, Print& out) const {
    if (index == 0) {
        out.print((int)delayMs_);
        out.print("ms");
    } else {
        out.print("FB ");
        out.print((int)(feedback_ * 100));
        out.print("%");
    }
}

}  // namespace fx
