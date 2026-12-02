#pragma once

#include "Effect.h"
#include "../dsp/DelayLine.h"
#include "../dsp/Lfo.h"

namespace fx {

class Flanger : public Effect {
public:
    Flanger();

    void  reset() override;
    void  setControls(float p1, float p2) override;
    float process(float x) override;
    void  printControl(int index, Print& out) const override;

private:
    dsp::DelayLine line_;
    dsp::Lfo       lfo_;

    float rateHz_   = 0.3f;  // f0
    float feedback_ = 0.5f;  // g
};

}  // namespace fx
