// REVERB  -  Schroeder reverberator
//
//  x --+--> comb 1 --+
//      +--> comb 2 --+--> (1/4) --> AP 1 --> AP 2 --> AP 3 --> wet
//      +--> comb 3 --+
//      +--> comb 4 --+
//
// 4 parallel feedback combs (build the dense, decaying tail):
//      c_k[n] = x[n-M_k] + g_k c_k[n-M_k],   H_k(z) = z^-M_k / (1 - g_k z^-M_k)
//
// 3 series Schroeder allpasses (increase echo density, flat |H|):
//      y[n]   = -g x[n] + x[n-M] + g y[n-M], H(z)   = (-g + z^-M) / (1 - g z^-M)
//
// Total system (LTI):
//      H(z) = A_1(z) A_2(z) A_3(z) * (1/4) sum_k H_k(z)
//
// Comb gains from the desired reverberation time T60 (time for the
// tail to decay by 60 dB). After T60*FS samples a comb has looped
// T60*FS/M_k times, so we need g_k^(T60*FS/M_k) = 10^-3:
//
//      g_k = 10^( -3 M_k / (T60 FS) )
//
// The delay lengths M_k are mutually prime, so the comb resonances
// do not line up (avoids a metallic sound).
//
// Output:  y[n] = (1 - m) x[n] + m wet[n]
//
// Knob 1: decay time T60 = 0.3..5 s
// Knob 2: wet/dry mix m  = 0..1

#include "Reverb.h"

namespace fx {

namespace {
// Classic Schroeder delay lengths (samples)
constexpr uint32_t kCombLength[Reverb::kNumCombs]         = {1687, 1601, 2053, 2251};
constexpr uint32_t kAllpassLength[Reverb::kNumAllpasses]  = {347, 113, 37};
constexpr float    kAllpassGain = 0.7f;

constexpr float kMinT60 = 0.3f;
constexpr float kMaxT60 = 5.0f;

DMAMEM float comb0[kCombLength[0]];
DMAMEM float comb1[kCombLength[1]];
DMAMEM float comb2[kCombLength[2]];
DMAMEM float comb3[kCombLength[3]];
DMAMEM float ap0[kAllpassLength[0]];
DMAMEM float ap1[kAllpassLength[1]];
DMAMEM float ap2[kAllpassLength[2]];
}  // namespace

Reverb::Reverb()
    : Effect("REVERB"),
      combs_{
          {comb0, kCombLength[0]},
          {comb1, kCombLength[1]},
          {comb2, kCombLength[2]},
          {comb3, kCombLength[3]},
      },
      allpasses_{
          {ap0, kAllpassLength[0], kAllpassGain},
          {ap1, kAllpassLength[1], kAllpassGain},
          {ap2, kAllpassLength[2], kAllpassGain},
      } {}

void Reverb::reset() {
    for (auto& c : combs_)     c.clear();
    for (auto& a : allpasses_) a.clear();
}

void Reverb::setControls(float p1, float p2) {
    t60_ = dsp::expMap(p1, kMinT60, kMaxT60);
    mix_ = p2;

    for (auto& c : combs_) {
        float g = powf(10.0f, -3.0f * c.delay() / (t60_ * dsp::FS));
        c.setFeedback(g);
    }
}

float Reverb::process(float x) {
    // Parallel combs
    float sum = 0.0f;
    for (auto& c : combs_) sum += c.process(x);

    // Series allpasses
    float wet = 0.25f * sum;
    for (auto& a : allpasses_) wet = a.process(wet);

    return (1.0f - mix_) * x + mix_ * wet;
}

void Reverb::printControl(int index, Print& out) const {
    if (index == 0) {
        out.print("T60 ");
        out.print(t60_, 1);
        out.print("s");
    } else {
        out.print("MIX ");
        out.print((int)(mix_ * 100));
        out.print("%");
    }
}

}  // namespace fx
