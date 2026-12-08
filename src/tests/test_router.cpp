#include <vector>
#include <string>
#include <map>
#include <cstdio>

#include "router/JsonConfigParser.h"
#include "router/MultichannelRouter.h"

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

static void test_json_parser_basic() {
    printf("  [RUN] test_json_parser_basic\n");
    const char* json = R"({
        "schema_version": "1.0",
        "format": "5.1.4",
        "standard": "ITU-R BS.1770-5",
        "annex": "Annex 3",
        "channel_weighting": "BS.2051 System B",
        "layers": {
            "middle": {
                "name": "Middle Layer",
                "channels": [
                    {"id": "L", "name": "Left", "azimuth": -30, "elevation": 0},
                    {"id": "R", "name": "Right", "azimuth": 30, "elevation": 0}
                ],
                "phantom_pairs": [["L","R"]]
            }
        }
    })";

    ssa::JsonConfigParser parser;
    ssa::ChannelConfig cfg;
    bool ok = parser.parse(json, cfg);
    if (!ok) {
        printf("    Parse error: %s\n", parser.getLastError().c_str());
    }
    CHECK(ok);
    CHECK(cfg.format == "5.1.4");
    CHECK(cfg.layers.size() == 1);
    CHECK(cfg.layers.count("middle") == 1);
    CHECK(cfg.layers.at("middle").channels.size() == 2);
    CHECK(cfg.layers.at("middle").channels[0].azimuth == -30.0f);
    CHECK(cfg.layers.at("middle").phantomPairs.size() == 1);
}

static void test_router_51() {
    printf("  [RUN] test_router_51\n");
    auto cfg = ssa::MultichannelRouter::buildDefaultConfig51();
    ssa::MultichannelRouter router(cfg);

    size_t numSamples = 64;
    std::vector<std::vector<float>> buffers(6, std::vector<float>(numSamples, 0.0f));
    for (size_t i = 0; i < numSamples; ++i) buffers[0][i] = 1.0f; // L channel DC

    std::vector<const float*> ptrs;
    for (auto& b : buffers) ptrs.push_back(b.data());

    std::map<std::string, ssa::LayerAudioBuffers> output;
    router.route(ptrs, numSamples, output);

    CHECK(output.count("middle") == 1);
    CHECK(output.at("middle").channelData.size() == 6);
    CHECK(output.at("middle").channelIds[0] == "L");
    CHECK(output.at("middle").channelData[0][0] == 1.0f);
    CHECK(output.at("middle").channelData[1][0] == 0.0f);
}

static void test_router_514() {
    printf("  [RUN] test_router_514\n");
    auto cfg = ssa::MultichannelRouter::buildDefaultConfig514();
    ssa::MultichannelRouter router(cfg);

    size_t numSamples = 32;
    std::vector<std::vector<float>> buffers(10, std::vector<float>(numSamples, 0.5f));
    std::vector<const float*> ptrs;
    for (auto& b : buffers) ptrs.push_back(b.data());

    std::map<std::string, ssa::LayerAudioBuffers> output;
    router.route(ptrs, numSamples, output);

    CHECK(output.count("middle") == 1);
    CHECK(output.count("top") == 1);
    CHECK(output.at("middle").channelData.size() == 6);
    CHECK(output.at("top").channelData.size() == 4);
    CHECK(output.at("top").channelData[0][0] == 0.5f);
}

void run_router_tests() {
    printf("\n[Router Tests]\n");
    test_json_parser_basic();
    test_router_51();
    test_router_514();
}
