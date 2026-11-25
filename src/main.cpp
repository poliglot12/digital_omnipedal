// =============================================================================
// OmniPedal - digital multi-effects guitar pedal
// EECS 50: Signals and Systems, University of California, Irvine
//
// Teensy 4.0 + Audio Shield Rev D (SGTL5000). The DSP lives in lib/OmniDSP and
// runs inside the audio interrupt (src/AudioEngine.cpp). This file only wires
// the modules together and runs the non-real-time main loop:
//
//   every 10 ms    read knobs / selector, publish them to the audio callback
//   every 100 ms   refresh the OLED (only if something changed)
//   continuously   serial commands, periodic status
//
// Nothing in loop() can stall audio: the Audio Library processes blocks in an
// interrupt that pre-empts loop(), including the blocking OLED transfer.
// =============================================================================
#include <Arduino.h>
#include <Wire.h>

#include "AudioEngine.h"
#include "Config.h"
#include "Controls.h"
#include "Diagnostics.h"
#include "Display.h"
#include "HardwareConfig.h"

namespace {

uint32_t gLastLimited = 0;
uint32_t gLastClipMs = 0;
bool gClipSeen = false;

Display::View makeView(uint32_t now) {
    const AudioEngine::Stats s = AudioEngine::stats();
    if (s.limitedSamples != gLastLimited) {
        gLastLimited = s.limitedSamples;
        gLastClipMs = now;
        gClipSeen = true;
    }
    Display::View v;
    v.effect = Controls::selectedEffect();
    const float* p = Controls::pots();
    for (int i = 0; i < omni::kNumPots; ++i) v.pots[i] = p[i];
    v.showMaster = Controls::masterEnabled();
    v.masterPercent = 100.0f * Controls::masterPosition();
    v.clipping = gClipSeen && (now - gLastClipMs) < cfg::CLIP_HOLD_MS;
    // While a switch is in progress the old effect may still be active; only
    // report a memory error for the effect that is actually selected.
    v.effectReady = s.effectReady || s.activeEffect != v.effect;
    return v;
}

}  // namespace

void setup() {
    if (cfg::ENABLE_SERIAL_DEBUG || cfg::ENABLE_SERIAL_COMMANDS) Serial.begin(115200);

    Wire.begin();  // shared by SGTL5000 (0x0A) and OLED
    Wire.setClock(cfg::I2C_CLOCK_HZ);

    Controls::begin();
    AudioEngine::begin(Controls::selectedEffect(), Controls::pots(), Controls::masterGain());

    // The splash screen is shown once during boot; audio is already running.
    if (Display::begin()) delay(600);

    Diagnostics::begin();
}

void loop() {
    static uint32_t lastControls = 0;
    static uint32_t lastDisplay = 0;
    const uint32_t now = millis();

    if (now - lastControls >= cfg::CONTROL_PERIOD_MS) {
        Controls::update(now);
        AudioEngine::applyControls(Controls::selectedEffect(), Controls::pots(), Controls::masterGain());
        lastControls = now;
    }

    if (now - lastDisplay >= cfg::DISPLAY_PERIOD_MS) {
        Display::update(makeView(now));
        lastDisplay = now;
    }

    Diagnostics::poll(now);
}
