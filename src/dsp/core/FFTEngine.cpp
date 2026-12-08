#include "FFTEngine.h"
#include "MathUtils.h"
#include <cmath>
#include <stdexcept>

namespace ssa {

FFTEngine::FFTEngine(size_t fftSize) {
    setFFTSize(fftSize);
}

void FFTEngine::setFFTSize(size_t fftSize) {
    if (fftSize < 2 || (fftSize & (fftSize - 1)) != 0) {
        throw std::invalid_argument("FFT size must be power of two and >= 2");
    }
    m_fftSize = fftSize;
    m_window = generateHannWindow(fftSize);
    m_scratch.resize(fftSize);
}

void FFTEngine::forward(const std::vector<float>& input,
                        std::vector<std::complex<float>>& output) {
    if (input.size() != m_fftSize) {
        throw std::invalid_argument("Input size must match FFT size");
    }

    // Apply window and copy to scratch
    for (size_t i = 0; i < m_fftSize; ++i) {
        m_scratch[i] = std::complex<float>(input[i] * m_window[i], 0.0f);
    }

    // FFT
    fft(m_scratch, false);

    // Output first half (0 .. Nyquist)
    size_t outSize = m_fftSize / 2 + 1;
    output.resize(outSize);
    for (size_t i = 0; i < outSize; ++i) {
        output[i] = m_scratch[i];
    }
}

void FFTEngine::inverse(const std::vector<std::complex<float>>& input,
                        std::vector<float>& output) {
    size_t expectedIn = m_fftSize / 2 + 1;
    if (input.size() != expectedIn) {
        throw std::invalid_argument("Input size must match FFT size / 2 + 1");
    }

    // Reconstruct full spectrum (conjugate symmetry)
    for (size_t i = 0; i < expectedIn; ++i) {
        m_scratch[i] = input[i];
    }
    for (size_t i = expectedIn; i < m_fftSize; ++i) {
        m_scratch[i] = std::conj(input[m_fftSize - i]);
    }

    fft(m_scratch, true);

    output.resize(m_fftSize);
    for (size_t i = 0; i < m_fftSize; ++i) {
        float w = m_window[i];
        output[i] = (w > 1e-6f) ? (m_scratch[i].real() / w) : 0.0f;
    }
}

void FFTEngine::magnitudeSpectrum(const std::vector<std::complex<float>>& complexData,
                                  std::vector<float>& magnitudes) {
    magnitudes.resize(complexData.size());
    for (size_t i = 0; i < complexData.size(); ++i) {
        magnitudes[i] = std::abs(complexData[i]);
    }
}

} // namespace ssa
