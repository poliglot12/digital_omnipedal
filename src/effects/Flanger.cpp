// FLANGER  -  swept comb filter with feedback
//
//      D[n] = Dmin + (Dmax - Dmin) (1 + sin(w0 n)) / 2     (0.3..5 ms)
//
//      w[n] = x[n] + g w[n - D[n]]
//      y[n] = ( x[n] + w[n - D[n]] ) / 2
//
// For a frozen delay D this is an LTI comb filter
//
//      H(z) = ( 1 + z^-D / (1 - g z^-D) ) / 2
//
// whose response has peaks/notches spaced FS/D Hz apart. Because D
// is only a few ms, the notches lie in the audible band; sweeping D
// slides the whole "comb" up and down the spectrum -> jet sound.
// Feedback g sharpens the peaks (poles move toward |z| = 1).
//
// Knob 1: rate      f0 = 0.05..2 Hz
// Knob 2: feedback  g  = 0..0.9

#include "Flanger.h"

namespace fx {

namespace {
constexpr float kMinDelayMs  = 0.3f;
constexpr float kMaxDelayMs  = 5.0f;
constexpr float kMinRateHz   = 0.05f;
constexpr float kMaxRateHz   = 2.0f;
constexpr float kMaxFeedback = 0.9f;

constexpr uint32_t kBufferLength = (uint32_t)dsp::msToSamples(kMaxDelayMs) + 4;

DMAMEM float buffer[kBufferLength];
}  // namespace

Flanger::Flanger()
    : Effect("FLANGER"),
      line_(buffer, kBufferLength) {}

void Flanger::reset() {
    line_.clear();
    lfo_.reset();
}

void Flanger::setControls(float p1, float p2) {
    rateHz_   = dsp::expMap(p1, kMinRateHz, kMaxRateHz);
    feedback_ = p2 * kMaxFeedback;
    lfo_.setFrequency(rateHz_);
}

float Flanger::process(float x) {
    float D = dsp::linMap(lfo_.nextUnipolar(),
                          dsp::msToSamples(kMinDelayMs),
                          dsp::msToSamples(kMaxDelayMs));

    float wD = line_.readFractional(D);  // w[n - D[n]]
    line_.write(x + feedback_ * wD);     // w[n]

    return 0.5f * (x + wD);              // y[n]
}

void Flanger::printControl(int index, Print& out) const {
    if (index == 0) {
        out.print(rateHz_, 2);
        out.print("Hz");
    } else {
        out.print("FB ");
        out.print((int)(feedback_ * 100));
        out.print("%");
    }
}

}  // namespace fx
