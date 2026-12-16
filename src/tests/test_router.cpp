#include <vector>
#include <string>
#include <map>
#include <set>
#include <cstdio>

#include "router/JsonConfigParser.h"
#include "router/MultichannelRouter.h"
#include "router/ChannelOrder.h"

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

static std::set<std::string> configChannelIds(const ssa::ChannelConfig& cfg) {
    std::set<std::string> ids;
    for (const auto& kv : cfg.layers)
        for (const auto& ch : kv.second.channels) ids.insert(ch.id);
    return ids;
}

// Every bus slot must resolve to a channel the config knows, one slot each.
static void checkBusIdsMatchConfig(const std::vector<std::string>& ids,
                                   const ssa::ChannelConfig& cfg) {
    const auto expected = configChannelIds(cfg);
    const std::set<std::string> got(ids.begin(), ids.end());
    CHECK(!ids.empty());
    CHECK(got.size() == ids.size());        // no duplicated id
    CHECK(got == expected);                 // same set as the config
}

static void test_channel_order_714() {
    printf("  [RUN] test_channel_order_714\n");
    auto cfg = ssa::MultichannelRouter::buildDefaultConfig714();

    const auto native = ssa::channelIdsForFormat(ssa::SurroundFormat::Layout714, ssa::ChannelOrder::Native);
    const auto juce   = ssa::channelIdsForFormat(ssa::SurroundFormat::Layout714, ssa::ChannelOrder::JuceCanonical);
    const auto logic  = ssa::channelIdsForFormat(ssa::SurroundFormat::Layout714, ssa::ChannelOrder::LogicAU);
    checkBusIdsMatchConfig(native, cfg);
    checkBusIdsMatchConfig(juce, cfg);
    checkBusIdsMatchConfig(logic, cfg);

    CHECK(native.size() == 12);
    CHECK(native[2] == "C");
    CHECK(native[6] == "Lsr");

    // JUCE's named-layout order: leftSurroundRear/rightSurroundRear are enum
    // 20/21, so they sort after the height channels 13..18.
    CHECK(juce.size() == 12);
    CHECK(juce[2] == "C");
    CHECK(juce[3] == "LFE");
    CHECK(juce[4] == "Lss");
    CHECK(juce[6] == "Tfl");
    CHECK(juce[9] == "Trr");
    CHECK(juce[10] == "Lsr");
    CHECK(juce[11] == "Rsr");

    // Logic AU: B order (L R rears sides ...) after the AU wrapper's Atmos "A"
    // remap moved C/LFE from slots 6/7 to 10/11.
    CHECK(logic.size() == 12);
    CHECK(logic[0] == "L");
    CHECK(logic[1] == "R");
    CHECK(logic[2] == "Lsr");
    CHECK(logic[3] == "Rsr");
    CHECK(logic[4] == "Lss");
    CHECK(logic[5] == "Rss");
    CHECK(logic[6] == "Tfl");
    CHECK(logic[9] == "Trr");
    CHECK(logic[10] == "C");
    CHECK(logic[11] == "LFE");
}

static void test_channel_order_712() {
    printf("  [RUN] test_channel_order_712\n");
    auto cfg = ssa::MultichannelRouter::buildDefaultConfig712();
    CHECK(cfg.layers.count("middle") == 1);
    CHECK(cfg.layers.count("top") == 1);
    CHECK(cfg.layers.at("middle").channels.size() == 8);
    CHECK(cfg.layers.at("top").channels.size() == 2);
    CHECK(cfg.layers.at("top").channels[0].id == "Tsl");
    CHECK(cfg.layers.at("top").channels[1].id == "Tsr");

    const auto native = ssa::channelIdsForFormat(ssa::SurroundFormat::Layout712, ssa::ChannelOrder::Native);
    const auto juce   = ssa::channelIdsForFormat(ssa::SurroundFormat::Layout712, ssa::ChannelOrder::JuceCanonical);
    const auto logic  = ssa::channelIdsForFormat(ssa::SurroundFormat::Layout712, ssa::ChannelOrder::LogicAU);
    checkBusIdsMatchConfig(native, cfg);
    checkBusIdsMatchConfig(juce, cfg);
    checkBusIdsMatchConfig(logic, cfg);

    CHECK(native == juce);
    CHECK(logic.size() == 10);
    CHECK(logic[2] == "Lsr");
    CHECK(logic[4] == "Lss");
    CHECK(logic[6] == "C");
    CHECK(logic[7] == "LFE");
    CHECK(logic[8] == "Tsl");
    CHECK(logic[9] == "Tsr");
}

static void test_channel_order_other_formats() {
    printf("  [RUN] test_channel_order_other_formats\n");
    auto cfg514 = ssa::MultichannelRouter::buildDefaultConfig514();
    auto cfg71  = ssa::MultichannelRouter::buildDefaultConfig71();
    auto cfg51  = ssa::MultichannelRouter::buildDefaultConfig51();

    for (auto order : { ssa::ChannelOrder::Native, ssa::ChannelOrder::JuceCanonical, ssa::ChannelOrder::LogicAU }) {
        checkBusIdsMatchConfig(ssa::channelIdsForFormat(ssa::SurroundFormat::Layout514, order), cfg514);
        checkBusIdsMatchConfig(ssa::channelIdsForFormat(ssa::SurroundFormat::Layout71,  order), cfg71);
        checkBusIdsMatchConfig(ssa::channelIdsForFormat(ssa::SurroundFormat::Layout51,  order), cfg51);
    }

    const auto logic51 = ssa::channelIdsForFormat(ssa::SurroundFormat::Layout51, ssa::ChannelOrder::LogicAU);
    CHECK(logic51[2] == "Ls");
    CHECK(logic51[4] == "C");
    CHECK(logic51[5] == "LFE");

    // Discrete-bus fallback by channel count.
    CHECK(ssa::formatForChannelCount(12, false) == ssa::SurroundFormat::Layout714);
    CHECK(ssa::formatForChannelCount(12, true)  == ssa::SurroundFormat::Layout714);
    CHECK(ssa::formatForChannelCount(10, false) == ssa::SurroundFormat::Layout514);
    CHECK(ssa::formatForChannelCount(10, true)  == ssa::SurroundFormat::Layout712);
    CHECK(ssa::formatForChannelCount(8, false)  == ssa::SurroundFormat::Layout71);
    CHECK(ssa::formatForChannelCount(6, false)  == ssa::SurroundFormat::Layout51);
}

void run_router_tests() {
    printf("\n[Router Tests]\n");
    test_json_parser_basic();
    test_router_51();
    test_router_514();
    test_channel_order_714();
    test_channel_order_712();
    test_channel_order_other_formats();
}
