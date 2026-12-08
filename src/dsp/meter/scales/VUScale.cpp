#include "meter/scales/VUScale.h"

#include "core/MathUtils.h"
#include <algorithm>
#include <cmath>

namespace ssa {

VUScale::VUScale(const MeterConfig& config)
    : config_(config) {}

void VUScale::prepare(double sampleRate, int blockSize) {
    sampleRate_ = sampleRate;

    int windowSize = static_cast<int>(
        config_.ballistics.integrationTimeMs * 0.001 * sampleRate_);
    if (windowSize < 1) windowSize = 1;
    window_.resize(static_cast<size_t>(windowSize));
    window_.reset();
}

void VUScale::process(const float* data, int numSamples) {
    for (int i = 0; i < numSamples; ++i) {
        window_.push(data[i] * data[i]);
    }
}

MeterReading VUScale::getReading() const {
    float dbfs = rmsDbFromBuffer(window_);
    float vuDb = dbfs - config_.scale.vuReferenceDbFS;

    MeterReading reading;
    reading.perChannel.push_back(vuDb);
    reading.maxLevelDb = vuDb;
    reading.peakHoldDb = vuDb;
    reading.clip = (dbfs >= 0.0f);
    reading.settled = window_.isFilled();
    return reading;
}

void VUScale::reset() {
    window_.reset();
}

MeterConfig VUScale::getConfig() const {
    return config_;
}

} // namespace ssa
