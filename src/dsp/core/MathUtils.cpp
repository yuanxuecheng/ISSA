#include "MathUtils.h"
#include <cmath>

namespace ssa {

void bitReversePermute(std::vector<std::complex<float>>& data) {
    size_t n = data.size();
    size_t j = 0;
    for (size_t i = 0; i < n; ++i) {
        if (i < j) {
            std::swap(data[i], data[j]);
        }
        size_t m = n >> 1;
        while (m >= 1 && j >= m) {
            j -= m;
            m >>= 1;
        }
        j += m;
    }
}

bool fft(std::vector<std::complex<float>>& data, bool inverse) {
    size_t n = data.size();
    if (n < 2 || (n & (n - 1)) != 0) {
        return false;
    }

    bitReversePermute(data);

    const float pi = static_cast<float>(std::acos(-1.0));
    float sign = inverse ? 1.0f : -1.0f;

    for (size_t step = 2; step <= n; step <<= 1) {
        float delta = sign * 2.0f * pi / static_cast<float>(step);
        float wnReal = std::cos(delta);
        float wnImag = std::sin(delta);
        for (size_t group = 0; group < n; group += step) {
            float wReal = 1.0f;
            float wImag = 0.0f;
            size_t half = step >> 1;
            for (size_t j = 0; j < half; ++j) {
                size_t evenIdx = group + j;
                size_t oddIdx = evenIdx + half;
                auto even = data[evenIdx];
                auto odd = data[oddIdx];
                // odd * w
                float tReal = odd.real() * wReal - odd.imag() * wImag;
                float tImag = odd.real() * wImag + odd.imag() * wReal;
                data[evenIdx] = std::complex<float>(even.real() + tReal, even.imag() + tImag);
                data[oddIdx] = std::complex<float>(even.real() - tReal, even.imag() - tImag);
                // w *= wn
                float nextWReal = wReal * wnReal - wImag * wnImag;
                float nextWImag = wReal * wnImag + wImag * wnReal;
                wReal = nextWReal;
                wImag = nextWImag;
            }
        }
    }

    if (inverse) {
        float scale = 1.0f / static_cast<float>(n);
        for (auto& c : data) {
            c *= scale;
        }
    }

    return true;
}

std::vector<float> generateHannWindow(size_t size) {
    std::vector<float> window(size);
    const float pi = static_cast<float>(std::acos(-1.0));
    for (size_t i = 0; i < size; ++i) {
        window[i] = 0.5f * (1.0f - std::cos(2.0f * pi * static_cast<float>(i) / static_cast<float>(size)));
    }
    return window;
}

} // namespace ssa
