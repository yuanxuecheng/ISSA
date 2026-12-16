#include "MultichannelRouter.h"
#include <cstring>

namespace ssa {

MultichannelRouter::MultichannelRouter(const ChannelConfig& config) {
    setConfig(config);
}

void MultichannelRouter::setConfig(const ChannelConfig& config) {
    m_config = config;
    validateAndCache();
}

void MultichannelRouter::validateAndCache() {
    m_inputToLayerChannelIndex.clear();
    m_inputLayerKeys.clear();
    // We assume input channel order matches the concatenation of all layer channels
    size_t globalIdx = 0;
    for (const auto& kv : m_config.layers) {
        const LayerConfig& layer = kv.second;
        for (size_t i = 0; i < layer.channels.size(); ++i) {
            m_inputLayerKeys.push_back(kv.first);
            m_inputToLayerChannelIndex.push_back(i);
            ++globalIdx;
        }
    }
}

void MultichannelRouter::route(const std::vector<const float*>& channelData,
                               size_t numSamples,
                               std::map<std::string, LayerAudioBuffers>& output) const {
    output.clear();

    // Initialize output structures for each layer
    for (const auto& kv : m_config.layers) {
        LayerAudioBuffers buf;
        buf.channelData.resize(kv.second.channels.size());
        buf.channelIds.reserve(kv.second.channels.size());
        buf.channelNames.reserve(kv.second.channels.size());
        for (const auto& ch : kv.second.channels) {
            buf.channelIds.push_back(ch.id);
            buf.channelNames.push_back(ch.name);
        }
        for (auto& vec : buf.channelData) {
            vec.resize(numSamples, 0.0f);
        }
        output[kv.first] = std::move(buf);
    }

    // Route data
    size_t maxInput = std::min(channelData.size(), m_inputLayerKeys.size());
    for (size_t i = 0; i < maxInput; ++i) {
        const std::string& layerKey = m_inputLayerKeys[i];
        size_t localIdx = m_inputToLayerChannelIndex[i];
        auto it = output.find(layerKey);
        if (it != output.end() && channelData[i] != nullptr) {
            std::memcpy(it->second.channelData[localIdx].data(), channelData[i], numSamples * sizeof(float));
        }
    }
}

// ------------------------------------------------------------------
// Default configurations
// ------------------------------------------------------------------

ChannelConfig MultichannelRouter::buildDefaultConfig714() {
    ChannelConfig cfg;
    cfg.schemaVersion = "1.0";
    cfg.format = "7.1.4";
    cfg.standard = "ITU-R BS.1770-5";
    cfg.annex = "Annex 3";
    cfg.channelWeighting = "BS.2051 System B";

    LayerConfig middle;
    middle.name = "Middle Layer";
    // Perimeter order: L -> C -> R -> surrounds (clockwise from front)
    middle.channels = {
        {"L",   "Left",         -30.0f,  0.0f, ""},
        {"C",   "Center",         0.0f,  0.0f, ""},
        {"R",   "Right",         30.0f,  0.0f, ""},
        {"LFE", "LFE",            0.0f,  0.0f, "lfe"},
        {"Rss", "Right Surround",110.0f,  0.0f, ""},
        {"Rsr", "Right Rear",    150.0f,  0.0f, ""},
        {"Lsr", "Left Rear",    -150.0f,  0.0f, ""},
        {"Lss", "Left Surround",-110.0f,  0.0f, ""},
    };
    middle.phantomPairs = {{"L","R"}, {"Lss","Rss"}, {"Lsr","Rsr"}};
    middle.adjacentPairs = {{"L","R"}, {"R","Rss"}, {"Rss","Rsr"}, {"Rsr","Lsr"}, {"Lsr","Lss"}, {"Lss","L"}};
    cfg.layers["middle"] = std::move(middle);

    LayerConfig top;
    top.name = "Top Layer";
    // Perimeter order: Tfl -> Tfr -> Trr -> Trl (clockwise from front)
    top.channels = {
        {"Tfl", "Top Front Left",  -45.0f, 45.0f, ""},
        {"Tfr", "Top Front Right",  45.0f, 45.0f, ""},
        {"Trr", "Top Rear Right",  135.0f, 45.0f, ""},
        {"Trl", "Top Rear Left",  -135.0f, 45.0f, ""},
    };
    top.phantomPairs = {{"Tfl","Tfr"}, {"Trl","Trr"}};
    top.adjacentPairs = {{"Tfl","Tfr"}, {"Tfr","Trr"}, {"Trr","Trl"}, {"Trl","Tfl"}};
    cfg.layers["top"] = std::move(top);

    return cfg;
}

ChannelConfig MultichannelRouter::buildDefaultConfig712() {
    ChannelConfig cfg;
    cfg.schemaVersion = "1.0";
    cfg.format = "7.1.2";
    cfg.standard = "ITU-R BS.1770-5";
    cfg.annex = "Annex 3";
    cfg.channelWeighting = "BS.2051 System B";

    // Same 7.1 bed as 7.1.4.
    LayerConfig middle;
    middle.name = "Middle Layer";
    middle.channels = {
        {"L",   "Left",         -30.0f,  0.0f, ""},
        {"C",   "Center",         0.0f,  0.0f, ""},
        {"R",   "Right",         30.0f,  0.0f, ""},
        {"LFE", "LFE",            0.0f,  0.0f, "lfe"},
        {"Rss", "Right Surround",110.0f,  0.0f, ""},
        {"Rsr", "Right Rear",    150.0f,  0.0f, ""},
        {"Lsr", "Left Rear",    -150.0f,  0.0f, ""},
        {"Lss", "Left Surround",-110.0f,  0.0f, ""},
    };
    middle.phantomPairs = {{"L","R"}, {"Lss","Rss"}, {"Lsr","Rsr"}};
    middle.adjacentPairs = {{"L","R"}, {"R","Rss"}, {"Rss","Rsr"}, {"Rsr","Lsr"}, {"Lsr","Lss"}, {"Lss","L"}};
    cfg.layers["middle"] = std::move(middle);

    // Two overhead speakers on the 90 degree axis (Dolby 7.1.2 top middle; AU
    // calls them Ltm/Rtm, VST3 Tsl/Tsr). On the square-room view they take the
    // same left/right axis as the side surrounds of the bed.
    LayerConfig top;
    top.name = "Top Layer";
    top.channels = {
        {"Tsl", "Top Side Left",  -90.0f, 45.0f, ""},
        {"Tsr", "Top Side Right",  90.0f, 45.0f, ""},
    };
    top.phantomPairs = {{"Tsl","Tsr"}};
    top.adjacentPairs = {{"Tsl","Tsr"}};
    cfg.layers["top"] = std::move(top);

    return cfg;
}

ChannelConfig MultichannelRouter::buildDefaultConfig514() {
    ChannelConfig cfg;
    cfg.schemaVersion = "1.0";
    cfg.format = "5.1.4";
    cfg.standard = "ITU-R BS.1770-5";
    cfg.annex = "Annex 3";
    cfg.channelWeighting = "BS.2051 System B";

    LayerConfig middle;
    middle.name = "Middle Layer";
    // Perimeter order: L -> C -> R -> Rs -> Ls (clockwise from front)
    middle.channels = {
        {"L",   "Left",         -30.0f,  0.0f, ""},
        {"C",   "Center",         0.0f,  0.0f, ""},
        {"R",   "Right",         30.0f,  0.0f, ""},
        {"LFE", "LFE",            0.0f,  0.0f, "lfe"},
        {"Rs",  "Right Surround",110.0f, 0.0f, ""},
        {"Ls",  "Left Surround", -110.0f, 0.0f, ""},
    };
    middle.phantomPairs = {{"L","R"}, {"Ls","Rs"}};
    middle.adjacentPairs = {{"L","R"}, {"R","Rs"}, {"Rs","Ls"}, {"Ls","L"}};
    cfg.layers["middle"] = std::move(middle);

    LayerConfig top;
    top.name = "Top Layer";
    // Perimeter order: Tfl -> Tfr -> Trr -> Trl (clockwise from front)
    top.channels = {
        {"Tfl", "Top Front Left",  -45.0f, 45.0f, ""},
        {"Tfr", "Top Front Right",  45.0f, 45.0f, ""},
        {"Trr", "Top Rear Right",  135.0f, 45.0f, ""},
        {"Trl", "Top Rear Left",  -135.0f, 45.0f, ""},
    };
    top.phantomPairs = {{"Tfl","Tfr"}, {"Trl","Trr"}};
    top.adjacentPairs = {{"Tfl","Tfr"}, {"Tfr","Trr"}, {"Trr","Trl"}, {"Trl","Tfl"}};
    cfg.layers["top"] = std::move(top);

    return cfg;
}

ChannelConfig MultichannelRouter::buildDefaultConfig51() {
    ChannelConfig cfg;
    cfg.schemaVersion = "1.0";
    cfg.format = "5.1";
    cfg.standard = "ITU-R BS.1770-5";
    cfg.annex = "Annex 3";
    cfg.channelWeighting = "BS.2051 System B";

    LayerConfig middle;
    middle.name = "Middle Layer";
    // Perimeter order: L -> C -> R -> Rs -> Ls (clockwise from front)
    middle.channels = {
        {"L",   "Left",         -30.0f,  0.0f, ""},
        {"C",   "Center",         0.0f,  0.0f, ""},
        {"R",   "Right",         30.0f,  0.0f, ""},
        {"LFE", "LFE",            0.0f,  0.0f, "lfe"},
        {"Rs",  "Right Surround",110.0f, 0.0f, ""},
        {"Ls",  "Left Surround", -110.0f, 0.0f, ""},
    };
    middle.phantomPairs = {{"L","R"}, {"Ls","Rs"}};
    middle.adjacentPairs = {{"L","R"}, {"R","Rs"}, {"Rs","Ls"}, {"Ls","L"}};
    cfg.layers["middle"] = std::move(middle);
    return cfg;
}

ChannelConfig MultichannelRouter::buildDefaultConfig71() {
    ChannelConfig cfg;
    cfg.schemaVersion = "1.0";
    cfg.format = "7.1";
    cfg.standard = "ITU-R BS.1770-5";
    cfg.annex = "Annex 3";
    cfg.channelWeighting = "BS.2051 System B";

    LayerConfig middle;
    middle.name = "Middle Layer";
    // Perimeter order: L -> C -> R -> surrounds (clockwise from front)
    middle.channels = {
        {"L",   "Left",         -30.0f,  0.0f, ""},
        {"C",   "Center",         0.0f,  0.0f, ""},
        {"R",   "Right",         30.0f,  0.0f, ""},
        {"LFE", "LFE",            0.0f,  0.0f, "lfe"},
        {"Rss", "Right Surround",110.0f,  0.0f, ""},
        {"Rsr", "Right Rear",    150.0f,  0.0f, ""},
        {"Lsr", "Left Rear",    -150.0f,  0.0f, ""},
        {"Lss", "Left Surround",-110.0f,  0.0f, ""},
    };
    middle.phantomPairs = {{"L","R"}, {"Lss","Rss"}, {"Lsr","Rsr"}};
    middle.adjacentPairs = {{"L","R"}, {"R","Rss"}, {"Rss","Rsr"}, {"Rsr","Lsr"}, {"Lsr","Lss"}, {"Lss","L"}};
    cfg.layers["middle"] = std::move(middle);
    return cfg;
}

} // namespace ssa
