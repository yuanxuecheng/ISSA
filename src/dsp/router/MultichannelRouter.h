#pragma once

#include "common/ChannelConfig.h"
#include <vector>
#include <map>
#include <string>
#include <cstddef>

namespace ssa {

// Grouped audio buffers per layer
struct LayerAudioBuffers {
    std::vector<std::vector<float>> channelData; // planar: one vector per channel
    std::vector<std::string> channelIds;
    std::vector<std::string> channelNames;
};

class MultichannelRouter {
public:
    MultichannelRouter() = default;
    explicit MultichannelRouter(const ChannelConfig& config);

    void setConfig(const ChannelConfig& config);
    const ChannelConfig& getConfig() const { return m_config; }

    // Input: planar channel buffers. channelData.size() == total channels in config order
    // Output: map layerKey -> LayerAudioBuffers
    // If input channels < config channels, missing channels are treated as silence.
    void route(const std::vector<const float*>& channelData,
               size_t numSamples,
               std::map<std::string, LayerAudioBuffers>& output) const;

    // Convenience: build a default 7.1.4 config
    static ChannelConfig buildDefaultConfig714();
    // Convenience: build a default 5.1.4 config
    static ChannelConfig buildDefaultConfig514();
    // Convenience: build a default 7.1.2 config (7.1 bed + two top side channels)
    static ChannelConfig buildDefaultConfig712();
    // Convenience: build a default 5.1 config
    static ChannelConfig buildDefaultConfig51();
    // Convenience: build a default 7.1 config
    static ChannelConfig buildDefaultConfig71();

private:
    ChannelConfig m_config;
    void validateAndCache();
    std::vector<size_t> m_inputToLayerChannelIndex; // maps global input index to layer-local index
    std::vector<std::string> m_inputLayerKeys;
};

} // namespace ssa
