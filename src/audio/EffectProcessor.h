#pragma once

// EFFECT PROCESSOR  (Teensy Audio Library node)
#include <Arduino.h>
#include <AudioStream.h>
#include "../effects/Effect.h"

class EffectProcessor : public AudioStream {
public:
    EffectProcessor() : AudioStream(1, inputQueue_) {}

    // Switch effect safely (clears its state first)
    void setEffect(fx::Effect* effect);

    void update() override;

private:
    audio_block_t* inputQueue_[1];
    fx::Effect* volatile effect_ = nullptr;
};
