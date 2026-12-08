#include "FilterEngine.h"
#include <cmath>

namespace ssa {

void Biquad::setCoefficients(float b0, float b1, float b2, float a1, float a2) {
    m_b = {b0, b1, b2};
    m_a = {a1, a2};
}

void Biquad::reset() {
    m_z1 = {0.0f, 0.0f};
    m_z2 = {0.0f, 0.0f};
}

float Biquad::process(float input) {
    // Direct Form II transposed
    float output = m_b[0] * input + m_z1[0];
    m_z1[0] = m_b[1] * input - m_a[0] * output + m_z2[0];
    m_z2[0] = m_b[2] * input - m_a[1] * output;
    return output;
}

void Biquad::processBlock(const float* input, float* output, size_t numSamples) {
    for (size_t i = 0; i < numSamples; ++i) {
        output[i] = process(input[i]);
    }
}

// ------------------------------------------------------------------

FilterEngine::FilterEngine(double sampleRate) {
    setSampleRate(sampleRate);
}

void FilterEngine::setSampleRate(double sampleRate) {
    m_sampleRate = sampleRate;
    designFilters();
    reset();
}

void FilterEngine::designFilters() {
    double fs = m_sampleRate;
    if (std::abs(fs - 48000.0) < 1.0) {
        // Exact coefficients from ITU-R BS.1770-5 for 48 kHz
        m_preFilter.setCoefficients(
            1.53512485958697f,
            -2.69169618940638f,
            1.19839281085285f,
            -1.69065929318241f,
            0.73248077421585f
        );
        m_rlbFilter.setCoefficients(
            1.0f,
            -2.0f,
            1.0f,
            -1.99004745483398f,
            0.99007225036621f
        );
    } else {
        // Bilinear approximation for arbitrary sample rates.
        // Note: exact analog prototype for the pre-filter is complex;
        // the approximations below are common in open-source implementations.
        {
            double f0 = 1681.974450955533;
            double Q = 0.7071752369554196;
            double K = std::tan(std::acos(-1.0) * f0 / fs);
            double norm = 1.0 / (K * K + K / Q + 1.0);
            double b0 = norm;
            double b1 = -2.0 * norm;
            double b2 = norm;
            double a1 = 2.0 * norm * (K * K - 1.0);
            double a2 = norm * (K * K - K / Q + 1.0);
            m_preFilter.setCoefficients(static_cast<float>(b0),
                                        static_cast<float>(b1),
                                        static_cast<float>(b2),
                                        static_cast<float>(a1),
                                        static_cast<float>(a2));
        }
        {
            double f0 = 38.13547087602444;
            double Q = 0.5003270373238773;
            double K = std::tan(std::acos(-1.0) * f0 / fs);
            double norm = 1.0 / (K * K + K / Q + 1.0);
            double b0 = norm;
            double b1 = -2.0 * norm;
            double b2 = norm;
            double a1 = 2.0 * norm * (K * K - 1.0);
            double a2 = norm * (K * K - K / Q + 1.0);
            m_rlbFilter.setCoefficients(static_cast<float>(b0),
                                        static_cast<float>(b1),
                                        static_cast<float>(b2),
                                        static_cast<float>(a1),
                                        static_cast<float>(a2));
        }
    }
}

float FilterEngine::processPreFilter(float input) {
    return m_preFilter.process(input);
}

void FilterEngine::processPreFilterBlock(const float* input, float* output, size_t numSamples) {
    m_preFilter.processBlock(input, output, numSamples);
}

float FilterEngine::processRLB(float input) {
    return m_rlbFilter.process(input);
}

void FilterEngine::processRLBBlock(const float* input, float* output, size_t numSamples) {
    m_rlbFilter.processBlock(input, output, numSamples);
}

float FilterEngine::processBoth(float input) {
    float tmp = m_preFilter.process(input);
    return m_rlbFilter.process(tmp);
}

void FilterEngine::processBothBlock(const float* input, float* output, size_t numSamples) {
    for (size_t i = 0; i < numSamples; ++i) {
        float tmp = m_preFilter.process(input[i]);
        output[i] = m_rlbFilter.process(tmp);
    }
}

void FilterEngine::reset() {
    m_preFilter.reset();
    m_rlbFilter.reset();
}

} // namespace ssa
