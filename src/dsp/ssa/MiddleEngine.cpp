#include "MiddleEngine.h"

namespace ssa {

MiddleEngine::MiddleEngine(const LayerConfig& config)
    : SSA2DEngineBase([&config]() -> SSA2DEngineBase::LayerSetup {
        SSA2DEngineBase::LayerSetup setup;
        setup.config = config;
        for (size_t i = 0; i < config.channels.size(); ++i) {
            setup.idToIndex[config.channels[i].id] = i;
        }
        return setup;
    }()) {
}

} // namespace ssa
