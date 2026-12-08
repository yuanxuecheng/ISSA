#pragma once

#include "common/SpatialData3D.h"
#include <vector>

namespace ssa {

// Compute a spherical Gaussian energy field from an arbitrary set of channels.
// Layout-agnostic: works for 5.1.4, 7.1.4, 9.1.6, Atmos objects, etc.
class SphericalEnergyEngine {
public:
    explicit SphericalEnergyEngine(int azRes = 256, int elRes = 128, float k = 8.0f);

    void setChannels(const std::vector<ChannelEnergy3D>& channels);
    void compute();

    const EnergyField3D& getField() const { return m_field; }

    void setSharpness(float k) { m_k = k; }
    float getSharpness() const { return m_k; }

private:
    EnergyField3D m_field;
    std::vector<ChannelEnergy3D> m_channels;
    float m_k = 8.0f;

    static void sphericalToCartesian(float az, float el, float& x, float& y, float& z);
    static float dotProduct(float x1, float y1, float z1, float x2, float y2, float z2);
};

} // namespace ssa
