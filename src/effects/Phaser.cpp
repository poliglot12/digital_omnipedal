// PHASER  -  swept allpass cascade
//
// Each stage is a first-order allpass:
//
//      s[n] = a x[n] + x[n-1] - a s[n-1],   H_ap(z) = (a + z^-1) / (1 + a z^-1)
//
// |H_ap| = 1 everywhere, only the PHASE changes (0 -> -pi, -pi/2 at fc).
// Four stages give a total phase of 0 -> -4pi.
//
//      u[n] = x[n] + g a[n-1]          (feedback for resonance)
//      a[n] = AP4(AP3(AP2(AP1(u[n]))))
//      y[n] = ( x[n] + a[n] ) / 2
//
// Adding the dry signal to the phase-shifted one cancels the
// frequencies where the total phase is -pi and -3pi -> 2 notches.
// Unlike the flanger, the notches are NOT harmonically spaced.
//
// The break frequency fc is swept exponentially by an LFO:
//
//      fc[n] = fmin (fmax/fmin)^((1 + sin(w0 n)) / 2)
//      a[n]  = (tan(pi fc/FS) - 1) / (tan(pi fc/FS) + 1)
//
// Knob 1: rate      f0 = 0.1..3 Hz
// Knob 2: feedback  g  = 0..0.75

#include "Phaser.h"

namespace fx {

namespace {
constexpr float kMinFcHz     = 200.0f;
constexpr float kMaxFcHz     = 2500.0f;
constexpr float kMinRateHz   = 0.1f;
constexpr float kMaxRateHz   = 3.0f;
constexpr float kMaxFeedback = 0.75f;
}  // namespace

void Phaser::reset() {
    for (auto& s : stages_) s.reset();
    lfo_.reset();
    lastWet_ = 0.0f;
}

void Phaser::setControls(float p1, float p2) {
    rateHz_   = dsp::expMap(p1, kMinRateHz, kMaxRateHz);
    feedback_ = p2 * kMaxFeedback;
    lfo_.setFrequency(rateHz_);
}

float Phaser::process(float x) {
    float fc = dsp::expMap(lfo_.nextUnipolar(), kMinFcHz, kMaxFcHz);
    float a  = dsp::FirstOrderAllpass::coefficient(fc);

    float s = x + feedback_ * lastWet_;       // u[n]
    for (auto& stage : stages_) s = stage.process(s, a);
    lastWet_ = s;                             // a[n]

    return 0.5f * (x + s);                    // y[n]
}

void Phaser::printControl(int index, Print& out) const {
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
