#include "DebouncedButton.h"

namespace ctl {

DebouncedButton::DebouncedButton(uint8_t pin, uint32_t debounceMs)
    : pin_(pin), debounceMs_(debounceMs) {}

void DebouncedButton::begin() {
    pinMode(pin_, INPUT_PULLUP);

    rawLevel_ = digitalRead(pin_);
    stableLevel_ = rawLevel_;
    changedAt_ = millis();
    pressEvent_ = false;
}

void DebouncedButton::update(uint32_t nowMs) {
    const bool level = digitalRead(pin_);

    if (level != rawLevel_) {
        // Still bouncing: restart the stability timer
        rawLevel_ = level;
        changedAt_ = nowMs;
        return;
    }

    if (level != stableLevel_ && nowMs - changedAt_ >= debounceMs_) {
        stableLevel_ = level;

        if (stableLevel_ == LOW) {
            pressEvent_ = true;
        }
    }
}

bool DebouncedButton::pressed() {
    const bool event = pressEvent_;
    pressEvent_ = false;
    return event;
}

} 
