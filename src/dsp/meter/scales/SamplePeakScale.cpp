#include "meter/scales/SamplePeakScale.h"

#include "core/MathUtils.h"
#include <algorithm>
#include <cmath>

namespace ssa {

SamplePeakScale::SamplePeakScale(const MeterConfig& config)
    : config_(config) {}

void SamplePeakScale::prepare(double sampleRate, int blockSize) {
    sampleRate_ = sampleRate;
    blockSize_ = blockSize;
    reset();

    float releaseRate = config_.ballistics.releaseRateDbPerSec;
    if (releaseRate <= 0.0f) releaseRate = 20.0f;
    releaseCoef_ = std::exp(-1.0f / (static_cast<float>(sampleRate_) * (1.0f / releaseRate)));
}

void SamplePeakScale::process(const float* data, int numSamples) {
    float peak = 0.0f;
    bool localClip = false;

    for (int i = 0; i < numSamples; ++i) {
        float s = std::abs(data[i]);
        if (s >= 1.0f) localClip = true;
        peak = std::max(peak, s);
    }

    float peakDb = dbFromLinear(peak);

    // Instant attack, exponential release.
    if (peakDb >= currentDb_) {
        currentDb_ = peakDb;
    } else {
        currentDb_ = std::max(peakDb, currentDb_ + dbFromLinear(releaseCoef_));
    }

    if (currentDb_ > peakHoldDb_) {
        peakHoldDb_ = currentDb_;
    }

    clip_ = localClip;
}

MeterReading SamplePeakScale::getReading() const {
    MeterReading reading;
    reading.perChannel.push_back(currentDb_);
    reading.maxLevelDb = currentDb_;
    reading.peakHoldDb = peakHoldDb_;
    reading.clip = clip_;
    reading.settled = true;
    return reading;
}

void SamplePeakScale::reset() {
    currentDb_ = -144.0f;
    peakHoldDb_ = -144.0f;
    clip_ = false;
}

MeterConfig SamplePeakScale::getConfig() const {
    return config_;
}

} // namespace ssa
