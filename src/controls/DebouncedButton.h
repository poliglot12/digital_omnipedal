#pragma once

// DEBOUNCED BUTTON  (active-low, internal pull-up)
#include <Arduino.h>

namespace ctl {

class DebouncedButton {
public:
    explicit DebouncedButton(uint8_t pin, uint32_t debounceMs = 10);

    // Enable the internal pull-up and load the initial state.
    void begin();

    // Sample the pin. Call every loop() iteration.
    void update(uint32_t nowMs);

    // True exactly once per press (on the debounced falling edge).
    bool pressed();

private:
    const uint8_t pin_;
    const uint32_t debounceMs_;

    bool rawLevel_ = HIGH;      // last raw reading
    bool stableLevel_ = HIGH;   // debounced level
    uint32_t changedAt_ = 0;    // when rawLevel_ last changed
    bool pressEvent_ = false;
};

}  // namespace ctl
