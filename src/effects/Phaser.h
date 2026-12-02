#pragma once

#include "Effect.h"
#include "../dsp/Filters.h"
#include "../dsp/Lfo.h"

namespace fx {

class Phaser : public Effect {
public:
    static constexpr int kNumStages = 4;

    Phaser() : Effect("PHASER") {}

    void  reset() override;
    void  setControls(float p1, float p2) override;
    float process(float x) override;
    void  printControl(int index, Print& out) const override;

private:
    dsp::FirstOrderAllpass stages_[kNumStages];
    dsp::Lfo               lfo_;

    float rateHz_   = 0.5f;  // f0
    float feedback_ = 0.3f;  // g
    float lastWet_  = 0.0f;  // a[n-1], used for feedback
};

}  // namespace fx
