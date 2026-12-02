// ==========================================
// BYPASS  -  identity system
// ==========================================
//
//      y[n] = x[n]
//
//      h[n] = delta[n],     H(z) = 1
//
// Linear, time-invariant, memoryless. Used as the reference signal.

#include "Bypass.h"

namespace fx {

float Bypass::process(float x) {
    return x;
}

void Bypass::printControl(int index, Print& out) const {
    out.print(index == 0 ? "P1 -" : "P2 -");
}

}  // namespace fx
