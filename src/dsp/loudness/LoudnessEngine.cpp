#include "LoudnessEngine.h"
#include "core/MathUtils.h"
#include <cmath>
#include <algorithm>
#include <numeric>

namespace ssa {

LoudnessEngine::LoudnessEngine(double sampleRate) {
    setSampleRate(sampleRate);
}

void LoudnessEngine::setSampleRate(double sampleRate) {
    m_sampleRate = sampleRate;
    m_filter.setSampleRate(sampleRate);

    m_momentaryWindowSamples = static_cast<size_t>(std::round(0.400 * sampleRate));
    m_shortTermWindowSamples = static_cast<size_t>(std::round(3.000 * sampleRate));
    m_stepSizeSamples = static_cast<size_t>(std::round(0.100 * sampleRate));

    reset();
}

void LoudnessEngine::setChannelConfig(const ChannelConfig& config) {
    m_config = config;
    configureWeights();
    reset();
}

void LoudnessEngine::configureWeights() {
    m_channelStates.clear();
    size_t totalChannels = 0;
    for (const auto& kv : m_config.layers) {
        totalChannels += kv.second.channels.size();
    }
    m_channelStates.reserve(totalChannels);

    for (const auto& kv : m_config.layers) {
        const LayerConfig& layer = kv.second;
        for (const auto& ch : layer.channels) {
            ChannelState state;
            state.filter.setSampleRate(m_sampleRate);
            // Default weights: non-LFE = 1.0, LFE = 0.0
            if (ch.type == "lfe") {
                state.weight = 0.0f;
            } else {
                state.weight = 1.0f;
            }
            state.filteredBuffer.resize(m_momentaryWindowSamples, 0.0f);
            m_channelStates.push_back(std::move(state));
        }
    }
}

void LoudnessEngine::reset() {
    for (auto& state : m_channelStates) {
        state.filter.reset();
        std::fill(state.filteredBuffer.begin(), state.filteredBuffer.end(), 0.0f);
        state.writePos = 0;
    }
    m_stepAccumulators.assign(m_channelStates.size(), 0.0f);
    m_stepSampleCounter = 0;
    m_integratedBlocks.clear();
    m_result = LoudnessResult();
}

void LoudnessEngine::processBlock(const std::vector<const float*>& channelData, size_t numSamples) {
    if (channelData.empty() || numSamples == 0) return;
    if (m_channelStates.empty()) return;

    size_t numChannels = std::min(channelData.size(), m_channelStates.size());

    // Process sample by sample to accumulate step-sized windows
    for (size_t n = 0; n < numSamples; ++n) {
        for (size_t ch = 0; ch < numChannels; ++ch) {
            float sample = channelData[ch] ? channelData[ch][n] : 0.0f;
            float filtered = m_channelStates[ch].filter.processBoth(sample);
            m_stepAccumulators[ch] += filtered * filtered;

            // Write to circular buffer for momentary/short-term windowing
            auto& buf = m_channelStates[ch].filteredBuffer;
            size_t pos = m_channelStates[ch].writePos;
            // We keep the full momentary window in the buffer.
            // For short-term we may need a larger buffer, but we'll just accumulate
            // step results for short-term to avoid huge buffers.
            buf[pos] = filtered;
            m_channelStates[ch].writePos = (pos + 1) % buf.size();
        }

        ++m_stepSampleCounter;
        if (m_stepSampleCounter >= m_stepSizeSamples) {
            updateStepResults();
            m_stepSampleCounter = 0;
            std::fill(m_stepAccumulators.begin(), m_stepAccumulators.end(), 0.0f);
        }
    }

    // Update true peak from raw input (approximate 4x oversampling)
    float tp = computeTruePeak(channelData, numSamples);
    if (tp > m_result.truePeak_dBTP) {
        m_result.truePeak_dBTP = tp;
    }
}

void LoudnessEngine::updateStepResults() {
    size_t numChannels = m_channelStates.size();
    if (numChannels == 0) return;

    // Compute mean square per channel over the momentary window
    std::vector<float> channelMeans(numChannels, 0.0f);
    size_t winSize = m_momentaryWindowSamples;
    for (size_t ch = 0; ch < numChannels; ++ch) {
        const auto& buf = m_channelStates[ch].filteredBuffer;
        double sum = 0.0;
        for (float v : buf) {
            sum += static_cast<double>(v) * static_cast<double>(v);
        }
        channelMeans[ch] = static_cast<float>(sum / static_cast<double>(winSize));
    }

    float weightedSum = computeWeightedSum(channelMeans);
    float momentaryLUFS = lufsFromSquare(weightedSum);

    m_result.momentaryLUFS = momentaryLUFS;
    if (momentaryLUFS > m_result.maxMomentaryLUFS) {
        m_result.maxMomentaryLUFS = momentaryLUFS;
    }

    // Store block for integrated and short-term
    IntegratedBlock block;
    block.lufs = momentaryLUFS;
    block.weightedSum = weightedSum;
    m_integratedBlocks.push_back(block);

    // Short-term: last 30 blocks (3s / 100ms)
    const size_t shortTermBlocks = 30;
    size_t start = m_integratedBlocks.size() > shortTermBlocks
                       ? m_integratedBlocks.size() - shortTermBlocks : 0;
    double stSum = 0.0;
    for (size_t i = start; i < m_integratedBlocks.size(); ++i) {
        stSum += static_cast<double>(m_integratedBlocks[i].weightedSum);
    }
    size_t count = m_integratedBlocks.size() - start;
    if (count > 0) {
        float stMean = static_cast<float>(stSum / static_cast<double>(count));
        m_result.shortTermLUFS = lufsFromSquare(stMean);
        if (m_result.shortTermLUFS > m_result.maxShortTermLUFS) {
            m_result.maxShortTermLUFS = m_result.shortTermLUFS;
        }
    }

    computeIntegratedLoudness();
}

float LoudnessEngine::computeWeightedSum(const std::vector<float>& channelMeans) const {
    double sum = 0.0;
    for (size_t i = 0; i < channelMeans.size() && i < m_channelStates.size(); ++i) {
        sum += static_cast<double>(channelMeans[i]) * static_cast<double>(m_channelStates[i].weight);
    }
    return static_cast<float>(sum);
}

void LoudnessEngine::computeIntegratedLoudness() {
    if (m_integratedBlocks.empty()) return;

    // Absolute gate: -70 LUFS
    double absSum = 0.0;
    size_t absCount = 0;
    for (const auto& b : m_integratedBlocks) {
        if (b.lufs > -70.0f) {
            absSum += static_cast<double>(b.weightedSum);
            ++absCount;
        }
    }
    if (absCount == 0) {
        m_result.integratedLUFS = -144.0f;
        return;
    }
    double absMean = absSum / static_cast<double>(absCount);
    float absLUFS = lufsFromSquare(static_cast<float>(absMean));

    // Relative gate: absLUFS - 10.0
    double relSum = 0.0;
    size_t relCount = 0;
    float relGate = absLUFS - 10.0f;
    for (const auto& b : m_integratedBlocks) {
        if (b.lufs > relGate) {
            relSum += static_cast<double>(b.weightedSum);
            ++relCount;
        }
    }
    if (relCount == 0) {
        m_result.integratedLUFS = -144.0f;
        return;
    }
    double relMean = relSum / static_cast<double>(relCount);
    m_result.integratedLUFS = lufsFromSquare(static_cast<float>(relMean));
}

float LoudnessEngine::computeTruePeak(const std::vector<const float*>& channelData, size_t numSamples) {
    // Approximate true peak with 4x linear interpolation oversampling
    float maxPeak = 0.0f;
    for (const float* ptr : channelData) {
        if (!ptr) continue;
        for (size_t i = 0; i + 1 < numSamples; ++i) {
            float y0 = ptr[i];
            float y1 = ptr[i + 1];
            // 4x means 3 interpolated points between each sample
            for (int k = 1; k <= 3; ++k) {
                float mu = static_cast<float>(k) * 0.25f;
                float y = y0 + (y1 - y0) * mu;
                float absY = std::abs(y);
                if (absY > maxPeak) maxPeak = absY;
            }
        }
        // Also check actual samples
        for (size_t i = 0; i < numSamples; ++i) {
            float absY = std::abs(ptr[i]);
            if (absY > maxPeak) maxPeak = absY;
        }
    }
    return dbFromLinear(maxPeak);
}

LoudnessResult LoudnessEngine::getResult() const {
    return m_result;
}

} // namespace ssa
