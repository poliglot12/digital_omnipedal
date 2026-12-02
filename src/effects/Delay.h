#pragma once

#include "Effect.h"
#include "../dsp/DelayLine.h"
#include "../dsp/Filters.h"

namespace fx {

class Delay : public Effect {
public:
    Delay();

    void  reset() override;
    void  setControls(float p1, float p2) override;
    float process(float x) override;
    void  printControl(int index, Print& out) const override;

private:
    dsp::DelayLine     line_;
    dsp::ParamSmoother delaySmoother_;

    float delayMs_       = 350.0f;
    float targetSamples_ = dsp::msToSamples(350.0f);  // D
    float feedback_      = 0.4f;                      // g
};

}  // namespace fx
