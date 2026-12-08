#include "meter/scales/LUFSMomentaryScale.h"

#include "core/MathUtils.h"
#include <algorithm>
#include <cmath>

namespace ssa {

LUFSMomentaryScale::LUFSMomentaryScale(const MeterConfig& config)
    : config_(config) {}

void LUFSMomentaryScale::prepare(double sampleRate, int blockSize) {
    sampleRate_ = sampleRate;

    int windowSize = static_cast<int>(
        config_.ballistics.integrationTimeMs * 0.001 * sampleRate_);
    if (windowSize < 1) windowSize = 1;
    window_.resize(static_cast<size_t>(windowSize));
    window_.reset();
}

void LUFSMomentaryScale::process(const float* data, int numSamples) {
    for (int i = 0; i < numSamples; ++i) {
        window_.push(data[i] * data[i]);
    }
}

MeterReading LUFSMomentaryScale::getReading() const {
    float lufs = -144.0f;
    if (window_.size() > 0) {
        float meanSquare = window_.sum() / static_cast<float>(window_.size());
        lufs = lufsFromSquare(meanSquare);
    }

    MeterReading reading;
    reading.perChannel.push_back(lufs);
    reading.maxLevelDb = lufs;
    reading.peakHoldDb = lufs;
    reading.clip = (lufs >= -1.0f);
    reading.settled = window_.isFilled();
    return reading;
}

void LUFSMomentaryScale::reset() {
    window_.reset();
}

MeterConfig LUFSMomentaryScale::getConfig() const {
    return config_;
}

} // namespace ssa
