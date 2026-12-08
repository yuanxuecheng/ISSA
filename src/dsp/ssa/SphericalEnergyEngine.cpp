#include "SphericalEnergyEngine.h"
#include <cmath>

namespace ssa {

namespace {
    inline float pi() {
        return static_cast<float>(std::acos(-1.0));
    }
}

SphericalEnergyEngine::SphericalEnergyEngine(int azRes, int elRes, float k)
    : m_k(k) {
    m_field.setSize(azRes, elRes);
}

void SphericalEnergyEngine::setChannels(const std::vector<ChannelEnergy3D>& channels) {
    m_channels = channels;
}

void SphericalEnergyEngine::sphericalToCartesian(float az, float el, float& x, float& y, float& z) {
    float azRad = az * pi() / 180.0f;
    float elRad = el * pi() / 180.0f;
    float cosEl = std::cos(elRad);
    x = cosEl * std::sin(azRad);
    y = cosEl * std::cos(azRad);
    z = std::sin(elRad);
}

float SphericalEnergyEngine::dotProduct(float x1, float y1, float z1,
                                         float x2, float y2, float z2) {
    return x1 * x2 + y1 * y2 + z1 * z2;
}

void SphericalEnergyEngine::compute() {
    const int azRes = m_field.azimuthResolution;
    const int elRes = m_field.elevationResolution;

    std::fill(m_field.energy.begin(), m_field.energy.end(), 0.0f);

    if (m_channels.empty() || azRes == 0 || elRes == 0)
        return;

    // Pre-convert channel directions to cartesian
    std::vector<float> chX, chY, chZ, chW;
    const size_t n = m_channels.size();
    chX.reserve(n);
    chY.reserve(n);
    chZ.reserve(n);
    chW.reserve(n);

    for (const auto& ch : m_channels) {
        float x, y, z;
        sphericalToCartesian(ch.azimuth, ch.elevation, x, y, z);
        chX.push_back(x);
        chY.push_back(y);
        chZ.push_back(z);
        chW.push_back(ch.level);
    }

    const float dAz = 360.0f / (azRes > 1 ? float(azRes - 1) : 1.0f);
    const float dEl = 180.0f / (elRes > 1 ? float(elRes - 1) : 1.0f);

    // Accumulate spherical Gaussians
    for (int elIdx = 0; elIdx < elRes; ++elIdx) {
        float elevation = -90.0f + dEl * float(elIdx);
        float elRad = elevation * pi() / 180.0f;
        float cosEl = std::cos(elRad);
        float sinEl = std::sin(elRad);

        for (int azIdx = 0; azIdx < azRes; ++azIdx) {
            float azimuth = -180.0f + dAz * float(azIdx);
            float azRad = azimuth * pi() / 180.0f;

            float dx = cosEl * std::sin(azRad);
            float dy = cosEl * std::cos(azRad);
            float dz = sinEl;

            float e = 0.0f;
            for (size_t i = 0; i < n; ++i) {
                if (chW[i] <= 0.0f)
                    continue;
                float dot = dotProduct(dx, dy, dz, chX[i], chY[i], chZ[i]);
                if (dot > 1.0f) dot = 1.0f;
                if (dot < -1.0f) dot = -1.0f;
                e += chW[i] * std::exp(m_k * (dot - 1.0f));
            }

            m_field.energy[elIdx * azRes + azIdx] = e;
        }
    }
}

} // namespace ssa
