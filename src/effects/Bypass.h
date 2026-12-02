#pragma once

#include "Effect.h"

namespace fx {

class Bypass : public Effect {
public:
    Bypass() : Effect("BYPASS") {}

    void  setControls(float, float) override {}
    float process(float x) override;
    void  printControl(int index, Print& out) const override;
};

}  // namespace fx
