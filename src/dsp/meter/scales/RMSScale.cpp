#include "meter/scales/RMSScale.h"

#include "core/MathUtils.h"
#include <algorithm>
#include <cmath>

namespace ssa {

RMSScale::RMSScale(const MeterConfig& config)
    : config_(config) {}

void RMSScale::prepare(double sampleRate, int blockSize) {
    sampleRate_ = sampleRate;

    int windowSize = static_cast<int>(
        config_.ballistics.integrationTimeMs * 0.001 * sampleRate_);
    if (windowSize < 1) windowSize = 1;
    window_.resize(static_cast<size_t>(windowSize));
    window_.reset();
}

void RMSScale::process(const float* data, int numSamples) {
    for (int i = 0; i < numSamples; ++i) {
        window_.push(data[i] * data[i]);
    }
}

MeterReading RMSScale::getReading() const {
    float db = rmsDbFromBuffer(window_);

    MeterReading reading;
    reading.perChannel.push_back(db);
    reading.maxLevelDb = db;
    reading.peakHoldDb = db;
    reading.clip = (db >= 0.0f);
    reading.settled = window_.isFilled();
    return reading;
}

void RMSScale::reset() {
    window_.reset();
}

MeterConfig RMSScale::getConfig() const {
    return config_;
}

} // namespace ssa
