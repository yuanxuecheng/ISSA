#pragma once

#include <string>
#include <vector>
#include <map>

namespace ssa {

struct ChannelInfo {
    std::string id;
    std::string name;
    float azimuth = 0.0f;
    float elevation = 0.0f;
    std::string type; // empty or "lfe"
};

struct LayerConfig {
    std::string name;
    std::vector<ChannelInfo> channels;
    std::vector<std::pair<std::string, std::string>> phantomPairs;
    // Pairs of physically adjacent channels around the ring, used only to drive
    // the correlation bowing of each polygon edge. Kept separate from
    // phantomPairs so the PSI average stays a front-stage measure.
    std::vector<std::pair<std::string, std::string>> adjacentPairs;
};

struct ChannelConfig {
    std::string schemaVersion;
    std::string format;
    std::string standard;
    std::string annex;
    std::string channelWeighting;
    std::map<std::string, LayerConfig> layers; // "middle", "top", etc.
};

} // namespace ssa
