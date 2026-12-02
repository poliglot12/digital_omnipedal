// DISTORTION  -  memoryless nonlinearity + tone filter
//
// 1) Soft clipping (nonlinear, memoryless, time-invariant):
//
//      v[n] = tanh(G x[n])
//
//    For small inputs v ~ G x (linear gain); for large inputs the
//    output saturates at +-1. Because the system is NOT linear, a pure
//    sinusoid at f0 comes out with new harmonics at 3f0, 5f0, ...
//    (tanh is odd, so only odd harmonics) -> the "distorted" sound.
//
// 2) Tone control, a one-pole lowpass (LTI) that tames the harsh
//    high harmonics:
//
//      y[n] = y[n-1] + a (v[n] - y[n-1]),   a = 1 - exp(-2*pi*fc/FS)
//
// Knob 1: drive  G  = 1..50  (exponential)
// Knob 2: tone   fc = 800..8000 Hz

#include "Distortion.h"

namespace fx {

namespace {
constexpr float kMinDrive   = 1.0f;
constexpr float kMaxDrive   = 50.0f;
constexpr float kMinToneHz  = 800.0f;
constexpr float kMaxToneHz  = 8000.0f;
constexpr float kOutputGain = 0.5f;   // clipped signal is near full scale
}  // namespace

void Distortion::reset() {
    tone_.reset();
}

void Distortion::setControls(float p1, float p2) {
    drive_  = dsp::expMap(p1, kMinDrive, kMaxDrive);
    toneHz_ = dsp::expMap(p2, kMinToneHz, kMaxToneHz);
    tone_.setCutoff(toneHz_);
}

float Distortion::process(float x) {
    float v = tanhf(drive_ * x);              // v[n]
    return kOutputGain * tone_.process(v);    // y[n]
}

void Distortion::printControl(int index, Print& out) const {
    if (index == 0) {
        out.print("DRV ");
        out.print(drive_, 1);
    } else {
        out.print("TONE ");
        out.print(toneHz_ / 1000.0f, 1);
        out.print("k");
    }
}

}  // namespace fx
