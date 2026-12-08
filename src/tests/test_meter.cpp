#include <cmath>
#include <cstdio>
#include <vector>

#include "meter/MeterConfig.h"
#include "meter/MeterEngine.h"
#include "meter/MeterReading.h"
#include "meter/scales/SamplePeakScale.h"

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

static void test_make_presets() {
    printf("  [RUN] test_make_presets\n");

    auto samplePeak = ssa::makePreset(ssa::MeterScale::SamplePeak);
    CHECK(!samplePeak.presetId.empty());
    CHECK(samplePeak.scale.type == ssa::MeterScale::SamplePeak);

    auto truePeak = ssa::makePreset(ssa::MeterScale::TruePeak);
    CHECK(!truePeak.presetId.empty());
    CHECK(truePeak.scale.type == ssa::MeterScale::TruePeak);

    auto vu = ssa::makePreset(ssa::MeterScale::VU);
    CHECK(!vu.presetId.empty());
    CHECK(vu.scale.type == ssa::MeterScale::VU);

    auto rms = ssa::makePreset(ssa::MeterScale::RMS);
    CHECK(!rms.presetId.empty());
    CHECK(rms.scale.type == ssa::MeterScale::RMS);

    auto lufs = ssa::makePreset(ssa::MeterScale::LUFSMomentary);
    CHECK(!lufs.presetId.empty());
    CHECK(lufs.scale.type == ssa::MeterScale::LUFSMomentary);

    auto din = ssa::makePreset(ssa::MeterScale::DIN);
    CHECK(!din.presetId.empty());
    CHECK(din.scale.type == ssa::MeterScale::DIN);

    auto bbc = ssa::makePreset(ssa::MeterScale::BBC);
    CHECK(!bbc.presetId.empty());
    CHECK(bbc.scale.type == ssa::MeterScale::BBC);

    auto dbfs10ms = ssa::makePreset(ssa::MeterScale::DBFS10ms);
    CHECK(!dbfs10ms.presetId.empty());
    CHECK(dbfs10ms.scale.type == ssa::MeterScale::DBFS10ms);
}

static void test_sample_peak_scale() {
    printf("  [RUN] test_sample_peak_scale\n");

    auto config = ssa::makePreset(ssa::MeterScale::SamplePeak);
    ssa::SamplePeakScale scale(config);
    scale.prepare(48000.0, 1024);

    std::vector<float> silence(480, 0.0f);
    scale.process(silence.data(), static_cast<int>(silence.size()));
    auto reading = scale.getReading();
    CHECK_NEAR(reading.maxLevelDb, -144.0f, 0.1f);

    scale.reset();
    std::vector<float> unity(480, 1.0f);
    scale.process(unity.data(), static_cast<int>(unity.size()));
    reading = scale.getReading();
    CHECK_NEAR(reading.maxLevelDb, 0.0f, 0.1f);
    CHECK(reading.clip);

    scale.reset();
    std::vector<float> half(480, 0.5f);
    scale.process(half.data(), static_cast<int>(half.size()));
    reading = scale.getReading();
    CHECK_NEAR(reading.maxLevelDb, -6.02f, 0.1f);
    CHECK(!reading.clip);
}

static void test_meter_engine_switch_and_reset() {
    printf("  [RUN] test_meter_engine_switch_and_reset\n");

    ssa::MeterEngine engine(ssa::makePreset(ssa::MeterScale::SamplePeak));
    engine.prepare(48000.0, 1024, 1);

    std::vector<float> unity(480, 1.0f);
    engine.process(unity.data(), 1, static_cast<int>(unity.size()));
    auto reading = engine.getReading();
    CHECK_NEAR(reading.maxLevelDb, 0.0f, 0.1f);
    CHECK(reading.clip);
    CHECK(reading.settled);

    engine.reset();
    reading = engine.getReading();
    CHECK_NEAR(reading.maxLevelDb, -144.0f, 0.1f);
    CHECK(!reading.clip);

    engine.setConfig(ssa::makePreset(ssa::MeterScale::RMS));
    engine.prepare(48000.0, 1024, 1);

    // RMS needs time to fill its window.
    std::vector<float> half(48000, 0.5f);
    engine.process(half.data(), 1, static_cast<int>(half.size()));
    reading = engine.getReading();
    CHECK_NEAR(reading.maxLevelDb, -6.02f, 0.5f);
    CHECK(reading.settled);
}

void run_meter_tests() {
    printf("\n[Meter Tests]\n");
    test_make_presets();
    test_sample_peak_scale();
    test_meter_engine_switch_and_reset();
}
