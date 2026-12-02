#pragma once

// DETENT ENCODER  (EC11 incremental encoder)
// Wraps the PJRC Encoder library, which decodes the A/B quadrature
// signals in pin-change interrupts (so no edge is lost while the
// main loop is busy, e.g. redrawing the OLED).
//
// The library counts every quadrature edge. An EC11 produces several
// edges per mechanical click ("detent"), so the raw count is divided
// down here, giving exactly one step per physical click.
//
// Contact bounce on A/B is harmless: quadrature decoding turns a
// bounce into +1 / -1 / +1 ..., which cancels out in the count.

#include <Arduino.h>
#include <Encoder.h>

namespace ctl {

class DetentEncoder {
public:
    // countsPerDetent: 4 for most EC11 parts (one full quadrature
    // cycle per click). Use 2 for encoders with half as many detents
    // as pulses (e.g. "15 pulses / 30 detents").
    // reversed: flip the direction instead of swapping the A/B wires.
    DetentEncoder(uint8_t pinA, uint8_t pinB,
                  int32_t countsPerDetent = 4,
                  bool reversed = false);

    // Configure the pins (internal pull-ups) and attach interrupts.
    void begin();

    // Number of detents turned since the last call.
    int read();

    // Raw quadrature count (diagnostics only).
    int32_t raw() { return encoder_.read(); }

private:
    Encoder encoder_;
    const uint8_t pinA_;
    const uint8_t pinB_;
    const int32_t countsPerDetent_;
    const bool reversed_;
    int32_t consumed_ = 0;
};

}
