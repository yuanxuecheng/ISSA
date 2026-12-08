#pragma once

#include <vector>
#include <cstddef>

namespace ssa {

// A single channel's 3D position and energy level
struct ChannelEnergy3D {
    float azimuth = 0.0f;   // -180 ~ +180 degrees
    float elevation = 0.0f; // -90 ~ +90 degrees
    float level = 0.0f;     // normalized 0..1
};

// Spherical energy field stored as a 2D lat-lon grid
struct EnergyField3D {
    int azimuthResolution = 0;   // width  (e.g. 256)
    int elevationResolution = 0; // height (e.g. 128)
    std::vector<float> energy;   // row-major [elevation][azimuth]

    float getEnergy(int azimuthIdx, int elevationIdx) const {
        if (azimuthIdx < 0 || azimuthIdx >= azimuthResolution) return 0.0f;
        if (elevationIdx < 0 || elevationIdx >= elevationResolution) return 0.0f;
        return energy[elevationIdx * azimuthResolution + azimuthIdx];
    }

    void setSize(int azRes, int elRes) {
        azimuthResolution = azRes;
        elevationResolution = elRes;
        energy.assign(azRes * elRes, 0.0f);
    }
};

} // namespace ssa
