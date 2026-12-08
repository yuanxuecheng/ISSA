#include <cstdio>
#include <cstdlib>

// Simple test harness
int g_testsPassed = 0;
int g_testsFailed = 0;

void runAllTests();

#define TEST(name) void test_##name()
#define RUN_TEST(name) do { \
    printf("  [RUN] " #name "\n"); \
    int prevPassed = g_testsPassed; \
    int prevFailed = g_testsFailed; \
    test_##name(); \
    if (g_testsFailed == prevFailed) { \
        printf("  [PASS] " #name "\n"); \
    } else { \
        printf("  [FAIL] " #name "\n"); \
    } \
} while(0)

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

int main(int argc, char** argv) {
    (void)argc; (void)argv;
    printf("Running ImmersiveSSA Phase 1 Tests\n");
    printf("==================================\n");
    runAllTests();
    printf("==================================\n");
    printf("Results: %d passed, %d failed\n", g_testsPassed, g_testsFailed);
    return g_testsFailed > 0 ? 1 : 0;
}

// Include test files to register their run functions
extern void run_core_dsp_tests();
extern void run_router_tests();
extern void run_loudness_tests();
extern void run_ssa_tests();
extern void run_meter_tests();
extern void run_layout_tests();

void runAllTests() {
    run_core_dsp_tests();
    run_router_tests();
    run_loudness_tests();
    run_ssa_tests();
    run_meter_tests();
    run_layout_tests();
}
