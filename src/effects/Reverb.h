#pragma once

#include "Effect.h"
#include "../dsp/Filters.h"

namespace fx {

class Reverb : public Effect {
public:
    static constexpr int kNumCombs     = 4;
    static constexpr int kNumAllpasses = 3;

    Reverb();

    void  reset() override;
    void  setControls(float p1, float p2) override;
    float process(float x) override;
    void  printControl(int index, Print& out) const override;

private:
    dsp::FeedbackComb     combs_[kNumCombs];
    dsp::SchroederAllpass allpasses_[kNumAllpasses];

    float t60_ = 1.5f;  // reverberation time [s]
    float mix_ = 0.3f;  // m
};

}  // namespace fx
