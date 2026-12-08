#include <vector>
#include <complex>
#include <cmath>
#include <cstdio>

#include "core/MathUtils.h"
#include "core/FFTEngine.h"
#include "core/FilterEngine.h"

extern int g_testsPassed;
extern int g_testsFailed;

#define CHECK(cond) do { \
    if (!(cond)) { \
        printf("    ASSERTION FAILED: %s at %s:%d\n", #cond, __FILE__, __LINE__); \
        ++g_testsFailed; \
    } else { \
        ++g_testsPassed; \
    } \
} while(0)

#define CHECK_NEAR(val, expected, tolerance) do { \
    float _v = (val); \
    float _e = (expected); \
    float _t = (tolerance); \
    if (std::abs(_v - _e) > _t) { \
        printf("    ASSERTION FAILED: |%f - %f| > %f at %s:%d\n", _v, _e, _t, __FILE__, __LINE__); \
        ++g_testsFailed; \
    } else { \
        ++g_testsPassed; \
    } \
} while(0)

static void test_math_utils() {
    printf("  [RUN] test_math_utils\n");
    CHECK_NEAR(ssa::dbFromLinear(1.0f), 0.0f, 0.001f);
    CHECK_NEAR(ssa::dbFromLinear(0.0f), -144.0f, 0.001f);
    CHECK_NEAR(ssa::linearFromDb(-6.0f), 0.501f, 0.01f);
    CHECK_NEAR(ssa::clamp(1.5f, -1.0f, 1.0f), 1.0f, 0.001f);
    CHECK_NEAR(ssa::clamp(-2.0f, -1.0f, 1.0f), -1.0f, 0.001f);
}

static void test_fft_roundtrip() {
    printf("  [RUN] test_fft_roundtrip\n");
    ssa::FFTEngine fftEngine(256);
    std::vector<float> input(256, 0.0f);
    input[10] = 1.0f;
    input[20] = -0.5f;

    std::vector<std::complex<float>> spectrum;
    fftEngine.forward(input, spectrum);

    std::vector<float> output;
    fftEngine.inverse(spectrum, output);

    float maxError = 0.0f;
    for (size_t i = 0; i < input.size(); ++i) {
        float err = std::abs(input[i] - output[i]);
        if (err > maxError) maxError = err;
    }
    CHECK(maxError < 0.001f);
}

static void test_fft_impulse() {
    printf("  [RUN] test_fft_impulse\n");
    ssa::FFTEngine fftEngine(64);
    std::vector<float> input(64, 0.0f);
    input[0] = 1.0f; // impulse

    std::vector<std::complex<float>> spectrum;
    fftEngine.forward(input, spectrum);

    // DC should be 0.0 because Hann window at index 0 is 0.0
    float expectedDC = 0.0f;
    CHECK_NEAR(std::abs(spectrum[0]), expectedDC, 0.01f);
}

static void test_filter_highpass() {
    printf("  [RUN] test_filter_highpass\n");
    ssa::FilterEngine filter(48000.0);
    filter.reset();

    // Generate 20 Hz sine, filter should attenuate it
    const size_t N = 4800; // 100 ms
    std::vector<float> in(N);
    std::vector<float> out(N);
    for (size_t i = 0; i < N; ++i) {
        in[i] = std::sin(2.0f * static_cast<float>(std::acos(-1.0)) * 20.0f * static_cast<float>(i) / 48000.0f);
    }

    filter.processBothBlock(in.data(), out.data(), N);

    // Measure RMS before and after
    double inRMS = 0.0, outRMS = 0.0;
    for (size_t i = N / 2; i < N; ++i) { // skip transient
        inRMS += static_cast<double>(in[i]) * in[i];
        outRMS += static_cast<double>(out[i]) * out[i];
    }
    inRMS = std::sqrt(inRMS / (N / 2));
    outRMS = std::sqrt(outRMS / (N / 2));

    // 20 Hz should be heavily attenuated by the RLB + pre-filter combo
    float attenuationDb = ssa::dbFromLinear(static_cast<float>(outRMS / inRMS));
    CHECK(attenuationDb < -10.0f);
}

void run_core_dsp_tests() {
    printf("\n[CoreDSP Tests]\n");
    test_math_utils();
    test_fft_roundtrip();
    test_fft_impulse();
    test_filter_highpass();
}
