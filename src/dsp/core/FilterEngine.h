#pragma once

#include <vector>
#include <array>
#include <cstddef>

namespace ssa {

// Simple Biquad (2nd-order IIR) filter
class Biquad {
public:
    Biquad() = default;
    // Coefficients: b0, b1, b2, a1, a2 (a0 assumed 1.0)
    void setCoefficients(float b0, float b1, float b2, float a1, float a2);
    void reset();
    float process(float input);
    void processBlock(const float* input, float* output, size_t numSamples);

private:
    std::array<float, 3> m_b{1.0f, 0.0f, 0.0f};
    std::array<float, 2> m_a{0.0f, 0.0f};
    std::array<float, 2> m_z1{0.0f, 0.0f}; // delay lines
    std::array<float, 2> m_z2{0.0f, 0.0f};
};

// Filter engine for ITU-R BS.1770-5 loudness measurement
class FilterEngine {
public:
    // Design filters at given sample rate
    explicit FilterEngine(double sampleRate = 48000.0);
    void setSampleRate(double sampleRate);

    // Stage 1: Pre-filter (high-pass, approximates head acoustic effects)
    float processPreFilter(float input);
    void processPreFilterBlock(const float* input, float* output, size_t numSamples);

    // Stage 2: RLB (Revised Low-frequency B) weighting filter (high-pass)
    float processRLB(float input);
    void processRLBBlock(const float* input, float* output, size_t numSamples);

    // Convenience: Stage 1 + Stage 2 in series
    float processBoth(float input);
    void processBothBlock(const float* input, float* output, size_t numSamples);

    void reset();

private:
    double m_sampleRate = 48000.0;
    Biquad m_preFilter;
    Biquad m_rlbFilter;
    void designFilters();
};

} // namespace ssa
