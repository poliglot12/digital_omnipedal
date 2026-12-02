#pragma once

// DELAY LINE  (circular buffer)

// Implements the delay operator  z^-D :

//      s[n]  -->  s[n - D]

// Usage per sample n:
//      float past = line.read(D);   // s[n - D]
//      line.write(s);               // store s[n]

// read() always refers to samples written BEFORE the current one,
// so valid integer delays are 1 <= D <= length.

// Fractional delays (needed when D(n) is modulated by an LFO) use
// linear interpolation between the two neighbouring samples:

//      s[n - D] ~ (1 - f) * s[n - i] + f * s[n - i - 1],
//      i = floor(D),  f = D - i

#include <string.h>
#include "Dsp.h"

namespace dsp {

class DelayLine {
public:
    DelayLine(float* buffer, uint32_t length)
        : buffer_(buffer), length_(length) {}

    void clear() {
        memset(buffer_, 0, length_ * sizeof(float));
        writeIndex_ = 0;
    }

    void write(float s) {
        buffer_[writeIndex_] = s;
        if (++writeIndex_ >= length_) writeIndex_ = 0;
    }

    // s[n - d],  1 <= d <= length
    float read(uint32_t d) const {
        uint32_t i = writeIndex_ + length_ - d;
        if (i >= length_) i -= length_;
        return buffer_[i];
    }

    float readFractional(float d) const {
        if (d < 1.0f) d = 1.0f;
        if (d > length_ - 1.0f) d = length_ - 1.0f;

        uint32_t i = (uint32_t)d;
        float f = d - (float)i;

        float a = read(i);
        float b = read(i + 1);
        return a + f * (b - a);
    }

    uint32_t length() const { return length_; }

private:
    float*   buffer_;
    uint32_t length_;
    uint32_t writeIndex_ = 0;
};

}
