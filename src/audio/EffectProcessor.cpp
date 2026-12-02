#include "EffectProcessor.h"
#include <Audio.h>  // AudioNoInterrupts()

namespace {
constexpr float kInt16ToFloat = 1.0f / 32768.0f;
constexpr float kFloatToInt16 = 32767.0f;

inline int16_t toInt16(float y) {
    // Saturate instead of wrapping around on overflow
    if (y > 1.0f)  y = 1.0f;
    if (y < -1.0f) y = -1.0f;
    return (int16_t)(y * kFloatToInt16);
}
}

void EffectProcessor::setEffect(fx::Effect* effect) {
    AudioNoInterrupts();
    effect->reset();
    effect_ = effect;
    AudioInterrupts();
}

void EffectProcessor::update() {
    audio_block_t* block = receiveWritable(0);
    if (!block) return;

    fx::Effect* effect = effect_;

    if (effect) {
        for (int n = 0; n < AUDIO_BLOCK_SAMPLES; n++) {
            float x = block->data[n] * kInt16ToFloat;  // x[n]
            float y = effect->process(x);              // y[n]
            block->data[n] = toInt16(y);
        }
    }

    transmit(block);
    release(block);
}
