#pragma once

#include "ISSA2DEngine.h"
#include "common/ChannelConfig.h"
#include <map>
#include <string>

namespace ssa {

// Common 2D SSA analysis implementation for any layer
class SSA2DEngineBase : public ISSA2DEngine {
public:
    struct LayerSetup {
        LayerConfig config;
        std::map<std::string, size_t> idToIndex; // maps channel id to channelData index
    };

    explicit SSA2DEngineBase(LayerSetup setup);

    void reset() override;
    void processBlock(const std::vector<const float*>& channelData,
                      const std::vector<std::string>& channelIds,
                      size_t numSamples) override;
    SpatialData2D getSpatialData() const override;

protected:
    LayerSetup m_setup;
    SpatialData2D m_data;
    std::vector<float> m_channelRMS; // accumulated RMS per channel
    std::vector<double> m_channelSumSquares;
    size_t m_totalSamples = 0;

    // Phase correlation accumulators per phantom pair (key="L-R")
    std::map<std::string, double> m_phaseSumProduct;
    std::map<std::string, double> m_phaseSumL2;
    std::map<std::string, double> m_phaseSumR2;

    void computeVectors();
    void computePSI();
    void computeDMI();
    void computePhaseCorrelations();
};

} // namespace ssa
