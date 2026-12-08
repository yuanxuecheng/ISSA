#pragma once

#include "common/SpatialData2D.h"
#include <vector>
#include <string>
#include <cstddef>

namespace ssa {

class ISSA2DEngine {
public:
    virtual ~ISSA2DEngine() = default;

    virtual void reset() = 0;

    // Process one block of planar audio for this layer
    virtual void processBlock(const std::vector<const float*>& channelData,
                              const std::vector<std::string>& channelIds,
                              size_t numSamples) = 0;

    virtual SpatialData2D getSpatialData() const = 0;
};

} // namespace ssa
