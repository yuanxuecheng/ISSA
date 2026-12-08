#include <vector>
#include <cmath>
#include <cstdio>

#include "ssa/MiddleEngine.h"
#include "ssa/TopEngine.h"
#include "router/MultichannelRouter.h"
#include "SSAVisualizer.h"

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

// Helper: fill buffer with DC value
static void fillDC(std::vector<float>& buf, float value) {
    for (auto& s : buf) s = value;
}

// Helper: fill buffer with sine wave
static void fillSine(std::vector<float>& buf, float freq, float sampleRate, float amplitude, float phaseOffset = 0.0f) {
    const float pi = static_cast<float>(std::acos(-1.0));
    float w = 2.0f * pi * freq / sampleRate;
    for (size_t i = 0; i < buf.size(); ++i) {
        buf[i] = amplitude * std::sin(w * static_cast<float>(i) + phaseOffset);
    }
}

// ─────────────────────────────────────────────────────────────
// 场景 1: 只有左前响 (L only)
// ─────────────────────────────────────────────────────────────
static void test_scene_L_only() {
    printf("\n  ════════════════════════════════════════════════════════════════\n");
    printf("  [场景 1] 只有左前 (L) 有信号\n");
    auto cfg = ssa::MultichannelRouter::buildDefaultConfig51();
    ssa::MiddleEngine engine(cfg.layers["middle"]);

    size_t N = 1000;
    std::vector<std::vector<float>> buffers(6, std::vector<float>(N, 0.0f));
    fillDC(buffers[0], 0.5f); // L = 0.5
    std::vector<const float*> ptrs;
    for (auto& b : buffers) ptrs.push_back(b.data());
    std::vector<std::string> ids = {"L", "R", "C", "LFE", "Ls", "Rs"};

    engine.processBlock(ptrs, ids, N);
    auto data = engine.getSpatialData();
    ssa::renderSSAtoConsole(data, cfg.layers["middle"]);

    CHECK(data.channelVectors[0].radius > 0.85f); // L dominates (absolute dB scale)
    CHECK(data.dmi.x < -0.2f); // center of gravity left
    CHECK(data.psi.position < -0.5f); // phantom image strongly left
}

// ─────────────────────────────────────────────────────────────
// 场景 2: 左前 + 右前 等音量 同相 (L = R, in-phase)
// ─────────────────────────────────────────────────────────────
static void test_scene_LR_equal_inphase() {
    printf("\n  ════════════════════════════════════════════════════════════════\n");
    printf("  [场景 2] 左前 + 右前 等音量 同相 (L = R, in-phase)\n");
    auto cfg = ssa::MultichannelRouter::buildDefaultConfig51();
    ssa::MiddleEngine engine(cfg.layers["middle"]);

    size_t N = 4800; // 100ms @ 48kHz
    float sampleRate = 48000.0f;
    std::vector<std::vector<float>> buffers(6, std::vector<float>(N, 0.0f));
    fillSine(buffers[0], 1000.0f, sampleRate, 0.5f, 0.0f);      // L sine
    fillSine(buffers[1], 1000.0f, sampleRate, 0.5f, 0.0f);      // R same sine (in-phase)
    std::vector<const float*> ptrs;
    for (auto& b : buffers) ptrs.push_back(b.data());
    std::vector<std::string> ids = {"L", "R", "C", "LFE", "Ls", "Rs"};

    engine.processBlock(ptrs, ids, N);
    auto data = engine.getSpatialData();
    ssa::renderSSAtoConsole(data, cfg.layers["middle"]);

    CHECK_NEAR(data.dmi.x, 0.0f, 0.1f); // center
    CHECK_NEAR(data.psi.position, 0.0f, 0.1f); // phantom center
    auto it = data.phaseCorrelations.find("L-R");
    if (it != data.phaseCorrelations.end()) {
        CHECK_NEAR(it->second, 1.0f, 0.05f); // strongly correlated
    }
}

// ─────────────────────────────────────────────────────────────
// 场景 3: 左前 + 右前 等音量 反相 (L = -R, out-of-phase)
// ─────────────────────────────────────────────────────────────
static void test_scene_LR_equal_outphase() {
    printf("\n  ════════════════════════════════════════════════════════════════\n");
    printf("  [场景 3] 左前 + 右前 等音量 反相 (L = -R, out-of-phase)\n");
    auto cfg = ssa::MultichannelRouter::buildDefaultConfig51();
    ssa::MiddleEngine engine(cfg.layers["middle"]);

    size_t N = 4800;
    float sampleRate = 48000.0f;
    std::vector<std::vector<float>> buffers(6, std::vector<float>(N, 0.0f));
    fillSine(buffers[0], 1000.0f, sampleRate, 0.5f, 0.0f);           // L sine
    const float pi = static_cast<float>(std::acos(-1.0));
    fillSine(buffers[1], 1000.0f, sampleRate, 0.5f, pi); // R inverted
    std::vector<const float*> ptrs;
    for (auto& b : buffers) ptrs.push_back(b.data());
    std::vector<std::string> ids = {"L", "R", "C", "LFE", "Ls", "Rs"};

    engine.processBlock(ptrs, ids, N);
    auto data = engine.getSpatialData();
    ssa::renderSSAtoConsole(data, cfg.layers["middle"]);

    CHECK_NEAR(data.dmi.x, 0.0f, 0.1f); // center (same energy both sides)
    CHECK_NEAR(data.psi.position, 0.0f, 0.1f); // phantom still center
    auto it = data.phaseCorrelations.find("L-R");
    if (it != data.phaseCorrelations.end()) {
        CHECK_NEAR(it->second, -1.0f, 0.05f); // strongly anti-correlated
    }
}

// ─────────────────────────────────────────────────────────────
// 场景 4: 左前大声 + 右前小声 (L loud, R quiet)
// ─────────────────────────────────────────────────────────────
static void test_scene_LR_unequal() {
    printf("\n  ════════════════════════════════════════════════════════════════\n");
    printf("  [场景 4] 左前大声 + 右前小声 (L=0.8, R=0.2)\n");
    auto cfg = ssa::MultichannelRouter::buildDefaultConfig51();
    ssa::MiddleEngine engine(cfg.layers["middle"]);

    size_t N = 1000;
    std::vector<std::vector<float>> buffers(6, std::vector<float>(N, 0.0f));
    fillDC(buffers[0], 0.8f); // L = 0.8
    fillDC(buffers[1], 0.2f); // R = 0.2
    std::vector<const float*> ptrs;
    for (auto& b : buffers) ptrs.push_back(b.data());
    std::vector<std::string> ids = {"L", "R", "C", "LFE", "Ls", "Rs"};

    engine.processBlock(ptrs, ids, N);
    auto data = engine.getSpatialData();
    ssa::renderSSAtoConsole(data, cfg.layers["middle"]);

    CHECK(data.dmi.x < -0.3f); // center of gravity left
    CHECK(data.psi.position < -0.3f); // phantom image left
}

// ─────────────────────────────────────────────────────────────
// 场景 5: 顶层-前右响 (Top layer)
// ─────────────────────────────────────────────────────────────
static void test_scene_top_only() {
    printf("\n  ════════════════════════════════════════════════════════════════\n");
    printf("  [场景 5] 顶层-前右 (Tfr) 有信号\n");
    auto cfg = ssa::MultichannelRouter::buildDefaultConfig514();
    ssa::TopEngine engine(cfg.layers["top"]);

    size_t N = 1000;
    std::vector<std::vector<float>> buffers(4, std::vector<float>(N, 0.0f));
    fillDC(buffers[1], 0.6f); // Tfr = 0.6
    std::vector<const float*> ptrs;
    for (auto& b : buffers) ptrs.push_back(b.data());
    std::vector<std::string> ids = {"Tfl", "Tfr", "Trl", "Trr"};

    engine.processBlock(ptrs, ids, N);
    auto data = engine.getSpatialData();
    ssa::renderSSAtoConsole(data, cfg.layers["top"]);

    CHECK(data.channelVectors[1].radius > 0.85f); // Tfr dominates (absolute dB scale)
    CHECK(data.dmi.x > 0.3f); // center of gravity right
}

void run_ssa_tests() {
    printf("\n[SSA 声场分析测试 - 字符画验证]\n");
    test_scene_L_only();
    test_scene_LR_equal_inphase();
    test_scene_LR_equal_outphase();
    test_scene_LR_unequal();
    test_scene_top_only();
}
