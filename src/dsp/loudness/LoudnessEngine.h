#pragma once

#include "common/ChannelConfig.h"
#include "core/FilterEngine.h"
#include <vector>
#include <string>
#include <cstddef>
#include <cstdint>

namespace ssa {

struct LoudnessResult {
    float momentaryLUFS = -144.0f;   // 400 ms window
    float shortTermLUFS = -144.0f;   // 3 s window
    float integratedLUFS = -144.0f;  // entire programme (gated)
    float truePeak_dBTP = -144.0f;   // dB True Peak
    float maxMomentaryLUFS = -144.0f;
    float maxShortTermLUFS = -144.0f;
};

class LoudnessEngine {
public:
    explicit LoudnessEngine(double sampleRate = 48000.0);

    void setSampleRate(double sampleRate);
    void setChannelConfig(const ChannelConfig& config);

    // Reset all accumulated state
    void reset();

    // Process one block of planar multichannel audio
    // channelData: one pointer per channel, all same length numSamples
    void processBlock(const std::vector<const float*>& channelData, size_t numSamples);

    // Get current results
    LoudnessResult getResult() const;

    // Individual readouts
    float getMomentaryLUFS() const { return m_result.momentaryLUFS; }
    float getShortTermLUFS() const { return m_result.shortTermLUFS; }
    float getIntegratedLUFS() const { return m_result.integratedLUFS; }
    float getTruePeak() const { return m_result.truePeak_dBTP; }

private:
    double m_sampleRate = 48000.0;
    ChannelConfig m_config;
    FilterEngine m_filter;
    LoudnessResult m_result;

    // Per-channel state
    struct ChannelState {
        FilterEngine filter;
        float weight = 1.0f;
        std::vector<float> filteredBuffer; // circular buffer for windowing
        size_t writePos = 0;
    };
    std::vector<ChannelState> m_channelStates;

    // Window parameters
    size_t m_momentaryWindowSamples = 0; // 400 ms
    size_t m_shortTermWindowSamples = 0; // 3 s
    size_t m_stepSizeSamples = 0;        // 100 ms for momentary/short-term update rate

    // Integrated loudness accumulation
    struct IntegratedBlock {
        float lufs = -144.0f;
        float weightedSum = 0.0f;
    };
    std::vector<IntegratedBlock> m_integratedBlocks;
    std::vector<float> m_stepAccumulators;
    size_t m_stepSampleCounter = 0;

    void configureWeights();
    void updateStepResults();
    void computeIntegratedLoudness();
    float computeTruePeak(const std::vector<const float*>& channelData, size_t numSamples);
    float computeWeightedSum(const std::vector<float>& channelMeans) const;
};

} // namespace ssa
