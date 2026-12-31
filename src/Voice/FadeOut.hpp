// FadeOut.hpp: takes the click out of a sudden stop. When sound is cut off mid-wave (All Sound Off, a
// plugin reset) the output would jump to zero in one sample; instead its last value slides to zero.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

class FadeOut {
public:
    static constexpr double kSeconds = 0.005;   // as long as a stolen voice's fade

    void setSampleRate(double sampleRate) {
        mLength = std::max(1u, uint32_t(std::lround(kSeconds * sampleRate)));
        clear();
    }
    void clear() { mLeft = mRight = 0.0f; mPosition = mLength; }

    // `left` and `right`: the last output of what was cut. Whatever still fades is carried along.
    void start(float left, float right) {
        if (!std::isfinite(left) || !std::isfinite(right) || (left == 0.0f && right == 0.0f)) return;
        const float g = gain();
        mLeft  = mLeft * g + left;
        mRight = mRight * g + right;
        mPosition = 0;
    }

    void process(uint32_t frameCount, float* left, float* right) {   // adds to the output
        for (uint32_t i = 0; i < frameCount && mPosition < mLength; ++i) {
            ++mPosition;
            const float g = gain();
            left[i]  += mLeft * g;
            right[i] += mRight * g;
        }
    }

private:
    // Half a cosine, 1 to 0: level at both ends, so the slide has no corners.
    float gain() const {
        if (mPosition >= mLength) return 0.0f;
        return 0.5f + 0.5f * std::cos(3.14159265f * float(mPosition) / float(mLength));
    }

    uint32_t mLength = 1, mPosition = 1;
    float mLeft = 0.0f, mRight = 0.0f;
};
