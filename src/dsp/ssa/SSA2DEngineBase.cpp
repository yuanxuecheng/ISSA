#include "SSA2DEngineBase.h"
#include "core/MathUtils.h"
#include <cmath>
#include <cstdint>

namespace ssa {
namespace {

// Correlation is needed for every polygon edge, but phantomPairs alone only
// covers the pairs the PSI indicator averages over. Merge the two lists,
// keeping the first occurrence of each pair id.
std::vector<std::pair<std::string, std::string>> correlationPairs(const LayerConfig& cfg) {
    std::vector<std::pair<std::string, std::string>> pairs = cfg.phantomPairs;
    for (const auto& p : cfg.adjacentPairs) {
        const std::string key = p.first + "-" + p.second;
        bool seen = false;
        for (const auto& existing : pairs) {
            if (existing.first + "-" + existing.second == key) {
                seen = true;
                break;
            }
        }
        if (!seen) pairs.push_back(p);
    }
    return pairs;
}

} // namespace

SSA2DEngineBase::SSA2DEngineBase(LayerSetup setup)
    : m_setup(std::move(setup)) {
    size_t n = m_setup.config.channels.size();
    m_channelRMS.assign(n, 0.0f);
    m_channelSumSquares.assign(n, 0.0);
    m_data.channelVectors.resize(n);
    reset();
}

void SSA2DEngineBase::reset() {
    std::fill(m_channelRMS.begin(), m_channelRMS.end(), 0.0f);
    std::fill(m_channelSumSquares.begin(), m_channelSumSquares.end(), 0.0);
    m_totalSamples = 0;
    m_data = SpatialData2D();
    m_data.channelVectors.resize(m_setup.config.channels.size());
    m_phaseSumProduct.clear();
    m_phaseSumL2.clear();
    m_phaseSumR2.clear();
}

void SSA2DEngineBase::processBlock(const std::vector<const float*>& channelData,
                                   const std::vector<std::string>& channelIds,
                                   size_t numSamples) {
    if (numSamples == 0) return;

    // Map input channel IDs to our layer channel indices
    std::vector<size_t> inputToLayerIndex(channelData.size(), SIZE_MAX);
    for (size_t i = 0; i < channelData.size() && i < channelIds.size(); ++i) {
        auto it = m_setup.idToIndex.find(channelIds[i]);
        if (it != m_setup.idToIndex.end()) {
            inputToLayerIndex[i] = it->second;
        }
    }

    size_t numLayerChs = m_setup.config.channels.size();
    std::vector<double> blockSumSquares(numLayerChs, 0.0);

    // Compute per-block sum of squares for each layer channel
    for (size_t n = 0; n < numSamples; ++n) {
        for (size_t ch = 0; ch < channelData.size(); ++ch) {
            size_t layerIdx = inputToLayerIndex[ch];
            if (layerIdx == SIZE_MAX || !channelData[ch]) continue;
            float s = channelData[ch][n];
            blockSumSquares[layerIdx] += static_cast<double>(s) * static_cast<double>(s);
        }
    }

    // Convert to RMS (current block only - oscilloscope mode)
    for (size_t i = 0; i < numLayerChs; ++i) {
        double meanSq = blockSumSquares[i] / static_cast<double>(numSamples);
        m_channelRMS[i] = static_cast<float>(std::sqrt(meanSq));
    }
    m_totalSamples = numSamples;

    // Compute per-block phase correlation for phantom pairs
    m_phaseSumProduct.clear();
    m_phaseSumL2.clear();
    m_phaseSumR2.clear();

    for (const auto& pair : correlationPairs(m_setup.config)) {
        auto itL = m_setup.idToIndex.find(pair.first);
        auto itR = m_setup.idToIndex.find(pair.second);
        if (itL == m_setup.idToIndex.end() || itR == m_setup.idToIndex.end()) continue;

        size_t inputIdxL = SIZE_MAX;
        size_t inputIdxR = SIZE_MAX;
        for (size_t i = 0; i < channelIds.size(); ++i) {
            if (channelIds[i] == pair.first) inputIdxL = i;
            if (channelIds[i] == pair.second) inputIdxR = i;
        }
        if (inputIdxL == SIZE_MAX || inputIdxR == SIZE_MAX) continue;
        if (!channelData[inputIdxL] || !channelData[inputIdxR]) continue;

        std::string pairId = pair.first + "-" + pair.second;
        double sumProd = 0.0;
        double sumL2 = 0.0;
        double sumR2 = 0.0;

        for (size_t n = 0; n < numSamples; ++n) {
            float sL = channelData[inputIdxL][n];
            float sR = channelData[inputIdxR][n];
            sumProd += static_cast<double>(sL) * static_cast<double>(sR);
            sumL2 += static_cast<double>(sL) * static_cast<double>(sL);
            sumR2 += static_cast<double>(sR) * static_cast<double>(sR);
        }

        m_phaseSumProduct[pairId] = sumProd;
        m_phaseSumL2[pairId] = sumL2;
        m_phaseSumR2[pairId] = sumR2;
    }

    computeVectors();
    computePSI();
    computeDMI();
    computePhaseCorrelations();

    // Total SPL (current block only)
    double totalPower = 0.0;
    for (double ss : blockSumSquares) {
        totalPower += ss;
    }
    if (numSamples > 0 && totalPower > 0.0) {
        double totalMeanSq = totalPower / static_cast<double>(numSamples);
        m_data.totalSPL = dbFromLinear(static_cast<float>(std::sqrt(totalMeanSq)));
    } else {
        m_data.totalSPL = -144.0f;
    }
}

void SSA2DEngineBase::computeVectors() {
    if (m_totalSamples == 0) return;

    // Visual radius is referenced to 0 dBFS (linear 1.0), not to the
    // loudest channel in the current block. A -60 dBFS floor keeps quiet
    // signals visible while ensuring only 0 dBFS reaches the outer edge.
    constexpr float minDb = -60.0f;

    for (size_t i = 0; i < m_setup.config.channels.size(); ++i) {
        const auto& ch = m_setup.config.channels[i];
        float rms = m_channelRMS[i];
        float spl = dbFromLinear(rms);
        float radius = (spl - minDb) / (-minDb);
        if (radius < 0.0f) radius = 0.0f;
        if (radius > 1.0f) radius = 1.0f;

        m_data.channelVectors[i].azimuth = ch.azimuth;
        m_data.channelVectors[i].radius = radius;
        m_data.channelVectors[i].spl = spl;
    }
}

void SSA2DEngineBase::computePSI() {
    if (m_totalSamples == 0) return;

    // Average PSI across all phantom pairs
    float totalPosition = 0.0f;
    float totalWidth = 0.0f;
    size_t pairCount = 0;

    for (const auto& pair : m_setup.config.phantomPairs) {
        auto itL = m_setup.idToIndex.find(pair.first);
        auto itR = m_setup.idToIndex.find(pair.second);
        if (itL == m_setup.idToIndex.end() || itR == m_setup.idToIndex.end()) continue;

        size_t idxL = itL->second;
        size_t idxR = itR->second;
        float rmsL = m_channelRMS[idxL];
        float rmsR = m_channelRMS[idxR];
        float sum = rmsL + rmsR;
        if (sum > 1e-12f) {
            float pos = (rmsR - rmsL) / sum; // -1 (L) to +1 (R)
            float width = 1.0f - std::abs(pos);
            totalPosition += pos;
            totalWidth += width;
            ++pairCount;
        }
    }

    if (pairCount > 0) {
        m_data.psi.position = totalPosition / static_cast<float>(pairCount);
        m_data.psi.width = totalWidth / static_cast<float>(pairCount);
    } else {
        m_data.psi.position = 0.0f;
        m_data.psi.width = 0.0f;
    }
}

void SSA2DEngineBase::computeDMI() {
    if (m_totalSamples == 0) return;

    double sumX = 0.0;
    double sumY = 0.0;
    double maxMag = 0.0;

    for (size_t i = 0; i < m_setup.config.channels.size(); ++i) {
        float azimuthDeg = m_setup.config.channels[i].azimuth;
        float azimuthRad = azimuthDeg * static_cast<float>(std::acos(-1.0)) / 180.0f;
        float mag = m_channelRMS[i];
        sumX += static_cast<double>(mag) * std::sin(static_cast<double>(azimuthRad));
        sumY += static_cast<double>(mag) * std::cos(static_cast<double>(azimuthRad));
        if (mag > maxMag) maxMag = mag;
    }

    if (maxMag > 1e-12f) {
        m_data.dmi.x = static_cast<float>(sumX / maxMag);
        m_data.dmi.y = static_cast<float>(sumY / maxMag);
        // Clamp to [-1, 1]
        m_data.dmi.x = clamp(m_data.dmi.x, -1.0f, 1.0f);
        m_data.dmi.y = clamp(m_data.dmi.y, -1.0f, 1.0f);
    } else {
        m_data.dmi.x = 0.0f;
        m_data.dmi.y = 0.0f;
    }
}

void SSA2DEngineBase::computePhaseCorrelations() {
    m_data.phaseCorrelations.clear();
    for (const auto& pair : correlationPairs(m_setup.config)) {
        std::string pairId = pair.first + "-" + pair.second;
        auto itProd = m_phaseSumProduct.find(pairId);
        auto itL2 = m_phaseSumL2.find(pairId);
        auto itR2 = m_phaseSumR2.find(pairId);
        if (itProd == m_phaseSumProduct.end() || itL2 == m_phaseSumL2.end() || itR2 == m_phaseSumR2.end()) {
            m_data.phaseCorrelations[pairId] = 0.0f;
            continue;
        }
        double l2 = itL2->second;
        double r2 = itR2->second;
        if (l2 > 1e-18 && r2 > 1e-18) {
            double corr = itProd->second / std::sqrt(l2 * r2);
            // Clamp to [-1, 1] to handle numerical errors
            if (corr > 1.0) corr = 1.0;
            if (corr < -1.0) corr = -1.0;
            m_data.phaseCorrelations[pairId] = static_cast<float>(corr);
        } else {
            m_data.phaseCorrelations[pairId] = 0.0f;
        }
    }
}

SpatialData2D SSA2DEngineBase::getSpatialData() const {
    return m_data;
}

} // namespace ssa
