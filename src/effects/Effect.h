#pragma once

// EFFECT INTERFACE
//
// Each effect is a discrete-time system  y[n] = T{ x[n] }  that is
// evaluated once per sample inside the audio interrupt.
//
// Two knobs (normalized 0..1) control each effect; the effect maps
// them to physical units (ms, Hz, gain...).

#include <Arduino.h>

namespace fx {

class Effect {
public:
    explicit Effect(const char* name) : name_(name) {}
    virtual ~Effect() = default;

    const char* name() const { return name_; }

    // Clear all internal state (delay lines, filter memories).
    // Called whenever the effect is selected.
    virtual void reset() {}

    // Update parameters from knob positions p1, p2 in [0, 1].
    virtual void setControls(float p1, float p2) = 0;

    // Compute one output sample y[n] from input x[n].
    virtual float process(float x) = 0;

    // Print a short label for knob 1 or 2 (e.g. "350ms") on the OLED.
    virtual void printControl(int index, Print& out) const = 0;

private:
    const char* name_;
};

}  // namespace fx
