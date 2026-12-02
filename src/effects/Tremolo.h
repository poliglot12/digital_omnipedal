#pragma once

#include "Effect.h"
#include "../dsp/Lfo.h"

namespace fx {

class Tremolo : public Effect {
public:
    Tremolo() : Effect("TREMOLO") {}

    void  reset() override;
    void  setControls(float p1, float p2) override;
    float process(float x) override;
    void  printControl(int index, Print& out) const override;

private:
    dsp::Lfo lfo_;

    float rateHz_ = 5.0f;  // f0
    float depth_  = 0.5f;  // d
};

}  // namespace fx
