#include "meter/scales/TruePeakScale.h"

#include "core/MathUtils.h"
#include <algorithm>
#include <cmath>

namespace ssa {

TruePeakScale::TruePeakScale(const MeterConfig& config)
    : config_(config) {}

void TruePeakScale::prepare(double sampleRate, int blockSize) {
    sampleRate_ = sampleRate;
    blockSize_ = blockSize;
    reset();

    float releaseRate = config_.ballistics.releaseRateDbPerSec;
    if (releaseRate <= 0.0f) releaseRate = 20.0f;
    releaseCoef_ = std::exp(-1.0f / (static_cast<float>(sampleRate_) * (1.0f / releaseRate)));
}

void TruePeakScale::process(const float* data, int numSamples) {
    constexpr int oversample = 4;
    float peak = 0.0f;
    bool localClip = false;

    for (int i = 0; i < numSamples - 1; ++i) {
        float y0 = data[std::max(0, i - 1)];
        float y1 = data[i];
        float y2 = data[i + 1];
        float y3 = data[std::min(numSamples - 1, i + 2)];

        for (int k = 0; k < oversample; ++k) {
            float mu = static_cast<float>(k) / static_cast<float>(oversample);
            float s = std::abs(cubicInterpolate(y0, y1, y2, y3, mu));
            if (s >= 1.0f) localClip = true;
            peak = std::max(peak, s);
        }
    }

    // Handle last sample if no interpolation possible.
    if (numSamples > 0) {
        for (int i = numSamples - 1; i < numSamples; ++i) {
            float s = std::abs(data[i]);
            if (s >= 1.0f) localClip = true;
            peak = std::max(peak, s);
        }
    }

    float peakDb = dbFromLinear(peak);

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

MeterReading TruePeakScale::getReading() const {
    MeterReading reading;
    reading.perChannel.push_back(currentDb_);
    reading.maxLevelDb = currentDb_;
    reading.peakHoldDb = peakHoldDb_;
    reading.clip = clip_;
    reading.settled = true;
    return reading;
}

void TruePeakScale::reset() {
    currentDb_ = -144.0f;
    peakHoldDb_ = -144.0f;
    clip_ = false;
}

MeterConfig TruePeakScale::getConfig() const {
    return config_;
}

} // namespace ssa
