#include "DetentEncoder.h"

namespace ctl {

DetentEncoder::DetentEncoder(uint8_t pinA, uint8_t pinB,
                             int32_t countsPerDetent, bool reversed)
    : pinA_(pinA),
      pinB_(pinB),
      countsPerDetent_(countsPerDetent),
      reversed_(reversed) {}

void DetentEncoder::begin() {
    encoder_.begin(pinA_, pinB_);
    consumed_ = encoder_.read();
}

int DetentEncoder::read() {
    const int32_t delta = encoder_.read() - consumed_;

    // Only whole detents count. Partial movement stays pending in 'delta'.
    // C++ division truncates toward zero, so symmetric for both directions.
    const int32_t steps = delta / countsPerDetent_;
    if (steps == 0) return 0;

    consumed_ += steps * countsPerDetent_;

    return reversed_ ? -steps : steps;
}

}  // namespace ctl
