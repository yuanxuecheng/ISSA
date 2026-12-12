#pragma once

#include <vector>
#include <map>
#include <string>
#include <cstddef>

namespace ssa {

struct SpatialVector2D {
    float azimuth = 0.0f;   // -180 ~ +180 degrees
    float radius = 0.0f;    // 0.0 ~ 1.0
    float spl = 0.0f;       // dB
};

struct PhantomSourceIndicator {
    float position = 0.0f;  // -1.0 (L) ~ +1.0 (R)
    float width = 0.0f;     // 0.0 ~ 1.0
};

struct DominanceIndicator {
    float x = 0.0f;         // -1.0 ~ +1.0
    float y = 0.0f;         // -1.0 ~ +1.0
};

struct SpatialData2D {
    std::vector<SpatialVector2D> channelVectors;
    PhantomSourceIndicator psi;
    DominanceIndicator dmi;
    float totalLoudness = -144.0f;  // LUFS
    // Silence until an engine publishes a block: a layer that is not present in
    // the current bus (e.g. no top layer on a 5.1 bus) must read -inf, not 0 dB.
    float totalSPL = -144.0f;       // dB
    // Phase correlation for each phantom pair: key="L-R", value=[-1,1]
    std::map<std::string, float> phaseCorrelations;
};

} // namespace ssa
