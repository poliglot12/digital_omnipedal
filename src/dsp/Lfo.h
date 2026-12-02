#pragma once

// ==========================================
// LOW-FREQUENCY OSCILLATOR
// ==========================================
//
// Discrete-time sinusoid generated with a phase accumulator:
//
//      phi[n] = (phi[n-1] + f0 / FS) mod 1
//      m[n]   = sin(2*pi * phi[n])
//
// which equals  sin(w0 * n)  with digital frequency  w0 = 2*pi*f0/FS.
// Changing f0 keeps the phase continuous (no clicks).

#include "Dsp.h"

namespace dsp {

class Lfo {
public:
    void setFrequency(float hz) { increment_ = hz / FS; }

    void reset(float phase = 0.0f) { phase_ = phase; }

    // Bipolar output in [-1, 1]
    float next() {
        float m = sinf(kTwoPi * phase_);
        phase_ += increment_;
        if (phase_ >= 1.0f) phase_ -= 1.0f;
        return m;
    }

    // Unipolar output in [0, 1]
    float nextUnipolar() { return 0.5f * (1.0f + next()); }

private:
    float phase_     = 0.0f;
    float increment_ = 0.0f;
};

} 
