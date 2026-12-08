#pragma once

#include <vector>
#include <complex>
#include <cstddef>

namespace ssa {

class FFTEngine {
public:
    explicit FFTEngine(size_t fftSize = 2048);

    void setFFTSize(size_t fftSize);
    size_t getFFTSize() const { return m_fftSize; }

    // Forward FFT: time-domain real input -> frequency-domain complex output
    // Input size must equal fftSize. Output size = fftSize / 2 + 1
    void forward(const std::vector<float>& input, std::vector<std::complex<float>>& output);

    // Inverse FFT: frequency-domain complex input -> time-domain real output
    // Input size must equal fftSize / 2 + 1. Output size = fftSize
    void inverse(const std::vector<std::complex<float>>& input, std::vector<float>& output);

    // Compute magnitude spectrum from complex output
    static void magnitudeSpectrum(const std::vector<std::complex<float>>& complexData,
                                  std::vector<float>& magnitudes);

private:
    size_t m_fftSize = 2048;
    std::vector<float> m_window;
    std::vector<std::complex<float>> m_scratch;
};

} // namespace ssa
