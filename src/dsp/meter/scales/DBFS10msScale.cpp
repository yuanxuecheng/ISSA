#include "meter/scales/DBFS10msScale.h"

#include "core/MathUtils.h"
#include <algorithm>
#include <cmath>

namespace ssa {

DBFS10msScale::DBFS10msScale(const MeterConfig& config)
    : config_(config) {}

void DBFS10msScale::prepare(double sampleRate, int blockSize) {
    sampleRate_ = sampleRate;

    int windowSize = static_cast<int>(
        config_.ballistics.integrationTimeMs * 0.001 * sampleRate_);
    if (windowSize < 1) windowSize = 1;
    window_.resize(static_cast<size_t>(windowSize));
    window_.reset();
}

void DBFS10msScale::process(const float* data, int numSamples) {
    for (int i = 0; i < numSamples; ++i) {
        float s = std::abs(data[i]);
        window_.push(s * s);
    }
}

MeterReading DBFS10msScale::getReading() const {
    float db = -144.0f;
    if (window_.size() > 0) {
        float sum = window_.sum();
        float meanSquare = sum / static_cast<float>(window_.size());
        db = dbFromLinear(std::sqrt(meanSquare));
    }

    MeterReading reading;
    reading.perChannel.push_back(db);
    reading.maxLevelDb = db;
    reading.peakHoldDb = db;
    reading.clip = (db >= 0.0f);
    reading.settled = window_.isFilled();
    return reading;
}

void DBFS10msScale::reset() {
    window_.reset();
}

MeterConfig DBFS10msScale::getConfig() const {
    return config_;
}

} // namespace ssa
