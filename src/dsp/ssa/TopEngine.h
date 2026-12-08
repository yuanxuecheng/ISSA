#pragma once

#include "SSA2DEngineBase.h"
#include "common/ChannelConfig.h"

namespace ssa {

class TopEngine : public SSA2DEngineBase {
public:
    explicit TopEngine(const LayerConfig& config);
};

} // namespace ssa
