#pragma once

#include "SSA2DEngineBase.h"
#include "common/ChannelConfig.h"

namespace ssa {

class MiddleEngine : public SSA2DEngineBase {
public:
    explicit MiddleEngine(const LayerConfig& config);
};

} // namespace ssa
