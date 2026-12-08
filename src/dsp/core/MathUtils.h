#pragma once

#include <cmath>
#include <algorithm>
#include <complex>
#include <vector>
#include <cstdint>

namespace ssa {

inline float dbFromLinear(float linear) {
    if (linear <= 0.0f) return -144.0f;
    return 20.0f * std::log10(linear);
}

inline float linearFromDb(float db) {
    return std::pow(10.0f, db * 0.05f);
}

inline float lufsFromSquare(float meanSquare) {
    if (meanSquare <= 0.0f) return -144.0f;
    return -0.691f + 10.0f * std::log10(meanSquare);
}

inline float clamp(float val, float minVal, float maxVal) {
    return std::max(minVal, std::min(maxVal, val));
}

// Simple iterative complex FFT, radix-2, in-place
// Returns false if size is not power of two
bool fft(std::vector<std::complex<float>>& data, bool inverse);

// Bit-reverse permutation helper
void bitReversePermute(std::vector<std::complex<float>>& data);

// Hann window
std::vector<float> generateHannWindow(size_t size);

// True peak interpolation helper (4x oversample equivalent via cubic)
inline float cubicInterpolate(float y0, float y1, float y2, float y3, float mu) {
    float a0 = y3 - y2 - y0 + y1;
    float a1 = y0 - y1 - a0;
    float a2 = y2 - y0;
    float a3 = y1;
    return a0 * mu * mu * mu + a1 * mu * mu + a2 * mu + a3;
}

} // namespace ssa
