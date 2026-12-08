#include <vector>
#include <cmath>
#include <cstdio>

#include "loudness/LoudnessEngine.h"
#include "router/MultichannelRouter.h"
#include "core/MathUtils.h"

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

static void test_loudness_silence() {
    printf("  [RUN] test_loudness_silence\n");
    auto cfg = ssa::MultichannelRouter::buildDefaultConfig51();
    ssa::LoudnessEngine engine(48000.0);
    engine.setChannelConfig(cfg);

    size_t N = 4800; // 100 ms
    std::vector<std::vector<float>> buffers(6, std::vector<float>(N, 0.0f));
    std::vector<const float*> ptrs;
    for (auto& b : buffers) ptrs.push_back(b.data());

    engine.processBlock(ptrs, N);
    auto res = engine.getResult();
    CHECK(res.momentaryLUFS < -100.0f);
    CHECK(res.integratedLUFS < -100.0f);
}

static void test_loudness_mono_fullscale() {
    printf("  [RUN] test_loudness_mono_fullscale\n");
    // A single full-scale sine on Center channel should yield around -3.0 LUFS (single channel, 1.0 weight)
    // Actually for mono full-scale sine, after K-weighting the loudness is roughly -3.0 LUFS
    auto cfg = ssa::MultichannelRouter::buildDefaultConfig51();
    ssa::LoudnessEngine engine(48000.0);
    engine.setChannelConfig(cfg);

    size_t N = 48000; // 1 second
    std::vector<std::vector<float>> buffers(6, std::vector<float>(N, 0.0f));
    for (size_t i = 0; i < N; ++i) {
        buffers[2][i] = std::sin(2.0f * static_cast<float>(std::acos(-1.0)) * 1000.0f * static_cast<float>(i) / 48000.0f);
    }
    std::vector<const float*> ptrs;
    for (auto& b : buffers) ptrs.push_back(b.data());

    engine.processBlock(ptrs, N);
    auto res = engine.getResult();
    // Momentary for 1kHz sine after K-weighting should be approximately -3.0 LUFS
    // Because K-weighting boosts high frequencies, 1kHz is slightly attenuated.
    // Actually measured value is usually around -3.0 ~ -4.0 LUFS for full scale sine.
    CHECK(res.momentaryLUFS > -10.0f);
    CHECK(res.momentaryLUFS < 0.0f);
    CHECK(res.integratedLUFS > -10.0f);
    CHECK(res.integratedLUFS < 0.0f);
}

static void test_loudness_true_peak() {
    printf("  [RUN] test_loudness_true_peak\n");
    ssa::LoudnessEngine engine(48000.0);
    auto cfg = ssa::MultichannelRouter::buildDefaultConfig51();
    engine.setChannelConfig(cfg);

    size_t N = 4800;
    std::vector<std::vector<float>> buffers(6, std::vector<float>(N, 0.0f));
    // Impulse
    buffers[0][10] = 1.0f;
    std::vector<const float*> ptrs;
    for (auto& b : buffers) ptrs.push_back(b.data());

    engine.processBlock(ptrs, N);
    auto res = engine.getResult();
    // True peak of full scale impulse should be around 0 dBTP (or slightly above with interpolation)
    CHECK(res.truePeak_dBTP > -1.0f);
    CHECK(res.truePeak_dBTP < 6.0f); // interpolation may overshoot
}

void run_loudness_tests() {
    printf("\n[Loudness Tests]\n");
    test_loudness_silence();
    test_loudness_mono_fullscale();
    test_loudness_true_peak();
}
