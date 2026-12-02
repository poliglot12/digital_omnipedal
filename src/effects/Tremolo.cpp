// TREMOLO  -  amplitude modulation
//
//      g[n] = 1 - (d/2) (1 + sin(w0 n)),    w0 = 2*pi*f0/FS
//      y[n] = g[n] x[n]
//
// The gain g[n] swings between 1 and 1-d. The system is linear but
// TIME-VARYING (a delayed input does not give a delayed output).
//
// Frequency domain: multiplication in time is convolution in
// frequency, so every input component at f gains sidebands at
// f +- f0 (classic AM spectrum).
//
// Knob 1: rate  f0 = 0.5..12 Hz
// Knob 2: depth d  = 0..1

#include "Tremolo.h"

namespace fx {

namespace {
constexpr float kMinRateHz = 0.5f;
constexpr float kMaxRateHz = 12.0f;
}  // namespace

void Tremolo::reset() {
    lfo_.reset();
}

void Tremolo::setControls(float p1, float p2) {
    rateHz_ = dsp::expMap(p1, kMinRateHz, kMaxRateHz);
    depth_  = p2;
    lfo_.setFrequency(rateHz_);
}

float Tremolo::process(float x) {
    float g = 1.0f - depth_ * lfo_.nextUnipolar();  // g[n]
    return g * x;                                   // y[n]
}

void Tremolo::printControl(int index, Print& out) const {
    if (index == 0) {
        out.print(rateHz_, 1);
        out.print("Hz");
    } else {
        out.print("DEP ");
        out.print((int)(depth_ * 100));
        out.print("%");
    }
}

}  // namespace fx
