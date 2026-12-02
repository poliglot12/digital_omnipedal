#pragma once

#include "Effect.h"
#include "../dsp/Filters.h"

namespace fx {

class Distortion : public Effect {
public:
    Distortion() : Effect("DISTORTION") {}

    void  reset() override;
    void  setControls(float p1, float p2) override;
    float process(float x) override;
    void  printControl(int index, Print& out) const override;

private:
    dsp::OnePoleLowpass tone_;

    float drive_  = 1.0f;     // G
    float toneHz_ = 3000.0f;  // fc
};

}  // namespace fx
