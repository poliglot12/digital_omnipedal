#pragma once

// ELEMENTARY LTI FILTERS
// The building blocks used by the effects, each written directly as
// its difference equation together with its transfer function H(z).
#include "Dsp.h"
#include "DelayLine.h"

namespace dsp {

// ------------------------------------------
// One-pole lowpass
//
//      y[n] = y[n-1] + a * (x[n] - y[n-1])
//
//      H(z) = a / (1 - (1 - a) z^-1),    a = 1 - exp(-2*pi*fc/FS)
// ------------------------------------------
class OnePoleLowpass {
public:
    void setCutoff(float fc) { a_ = 1.0f - expf(-kTwoPi * fc / FS); }

    void reset() { y1_ = 0.0f; }

    float process(float x) {
        y1_ += a_ * (x - y1_);
        return y1_;
    }

private:
    float a_  = 1.0f;
    float y1_ = 0.0f;
};

// ------------------------------------------
// One-pole parameter smoother (same equation as the lowpass,
// specified by a time constant tau instead of a cutoff).
// Removes "zipper noise" when a knob value jumps.

//      p[n] = p[n-1] + k * (target - p[n-1]),   k = 1 - exp(-1 / (tau*FS))
// ------------------------------------------
class ParamSmoother {
public:
    explicit ParamSmoother(float tauMs)
        : k_(1.0f - expf(-1.0f / msToSamples(tauMs))) {}

    void snap(float value) { y_ = value; }

    float process(float target) {
        y_ += k_ * (target - y_);
        return y_;
    }

private:
    float k_;
    float y_ = 0.0f;
};

// ------------------------------------------
// First-order allpass
//
//      y[n] = a x[n] + x[n-1] - a y[n-1]
//
//      H(z) = (a + z^-1) / (1 + a z^-1)
//
// |H(e^jw)| = 1 for all w; phase goes 0 -> -pi, passing -pi/2 at fc:
//      a = (tan(pi*fc/FS) - 1) / (tan(pi*fc/FS) + 1)
// ------------------------------------------
class FirstOrderAllpass {
public:
    static float coefficient(float fc) {
        float t = tanf(kPi * fc / FS);
        return (t - 1.0f) / (t + 1.0f);
    }

    void reset() { x1_ = y1_ = 0.0f; }

    float process(float x, float a) {
        float y = a * x + x1_ - a * y1_;
        x1_ = x;
        y1_ = y;
        return y;
    }

private:
    float x1_ = 0.0f;
    float y1_ = 0.0f;
};

// ------------------------------------------
// Feedback comb filter (Schroeder comb)
//
//      y[n] = x[n-M] + g y[n-M]
//
//      H(z) = z^-M / (1 - g z^-M)
//
// M poles evenly spaced on a circle of radius g^(1/M):
// resonant peaks every FS/M Hz. Stable for |g| < 1.
//
// Implemented with one delay line holding v[n] = x[n] + g v[n-M],
// so that y[n] = v[n-M].
// ------------------------------------------
class FeedbackComb {
public:
    FeedbackComb(float* buffer, uint32_t M) : line_(buffer, M) {}

    void clear() { line_.clear(); }

    void setFeedback(float g) { g_ = g; }

    uint32_t delay() const { return line_.length(); }

    float process(float x) {
        float vM = line_.read(line_.length());  // v[n-M]
        line_.write(x + g_ * vM);               // v[n]
        return vM;
    }

private:
    DelayLine line_;
    float g_ = 0.0f;
};

// ------------------------------------------
// Schroeder allpass
//
//      y[n] = -g x[n] + x[n-M] + g y[n-M]
//
//      H(z) = (-g + z^-M) / (1 - g z^-M),     |H(e^jw)| = 1
//
// Increases echo density without colouring the spectrum.
// Implemented in canonical form with one delay line:
//      v[n] = x[n] + g v[n-M]
//      y[n] = -g v[n] + v[n-M]
// ------------------------------------------
class SchroederAllpass {
public:
    SchroederAllpass(float* buffer, uint32_t M, float g)
        : line_(buffer, M), g_(g) {}

    void clear() { line_.clear(); }

    float process(float x) {
        float vM = line_.read(line_.length());  // v[n-M]
        float v  = x + g_ * vM;                 // v[n]
        line_.write(v);
        return -g_ * v + vM;
    }

private:
    DelayLine line_;
    float g_;
};

}  // namespace dsp
