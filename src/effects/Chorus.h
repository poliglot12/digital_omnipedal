#pragma once

#include "Effect.h"
#include "../dsp/DelayLine.h"
#include "../dsp/Lfo.h"

namespace fx {

class Chorus : public Effect {
public:
    Chorus();

    void  reset() override;
    void  setControls(float p1, float p2) override;
    float process(float x) override;
    void  printControl(int index, Print& out) const override;

private:
    dsp::DelayLine line_;
    dsp::Lfo       lfo1_;
    dsp::Lfo       lfo2_;

    float rateHz_  = 0.8f;  // f0
    float depthMs_ = 3.0f;  // A
};

}  // namespace fx
