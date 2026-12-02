#pragma once

// DSP COMMON DEFINITIONS
//
// Every effect in this project is a discrete-time system
//
//      y[n] = T{ x[n] }
//
// running at the sampling frequency FS.
// Signals are normalized floats in [-1, 1].

#include <Arduino.h>
#include <AudioStream.h>
#include <math.h>
#include <stdint.h>

namespace dsp {

constexpr float FS      = AUDIO_SAMPLE_RATE_EXACT;  // Sampling frequency [Hz]
constexpr float kPi     = 3.14159265358979f;
constexpr float kTwoPi  = 2.0f * kPi;

// Continuous time -> sample index:  n = t * FS
constexpr float msToSamples(float ms) {
    return ms * 0.001f * FS;
}

// Map a knob position t in [0, 1] linearly to [lo, hi]
inline float linMap(float t, float lo, float hi) {
    return lo + (hi - lo) * t;
}

// Map a knob position t in [0, 1] exponentially to [lo, hi].
// Used for frequencies and times, which we perceive logarithmically.
inline float expMap(float t, float lo, float hi) {
    return lo * powf(hi / lo, t);
}

}
