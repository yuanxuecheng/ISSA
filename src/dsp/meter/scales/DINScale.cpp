#include "meter/scales/DINScale.h"

#include "core/MathUtils.h"
#include <algorithm>
#include <cmath>

namespace ssa {

DINScale::DINScale(const MeterConfig& config)
    : config_(config) {}

void DINScale::prepare(double sampleRate, int blockSize) {
    sampleRate_ = sampleRate;
    reset();

    float attackMs = config_.ballistics.attackTimeMs;
    if (attackMs < 0.0f) attackMs = 5.0f;
    attackCoef_ = (attackMs <= 0.0f) ? 1.0f
        : std::exp(-1.0f / (static_cast<float>(sampleRate_) * attackMs * 0.001f));

    float returnTimeMs = config_.ballistics.returnTimeMs;
    if (returnTimeMs <= 0.0f) returnTimeMs = 1500.0f;
    // Exponential decay over returnTimeDb in returnTimeMs.
    returnCoef_ = std::exp(
        -1.0f * std::abs(config_.ballistics.returnTimeDb) / (static_cast<float>(sampleRate_) * (returnTimeMs * 0.001f / std::abs(config_.ballistics.returnTimeDb))));
}

void DINScale::process(const float* data, int numSamples) {
    float peak = 0.0f;
    bool localClip = false;

    for (int i = 0; i < numSamples; ++i) {
        float s = std::abs(data[i]);
        if (s >= 1.0f) localClip = true;
        peak = std::max(peak, s);
    }

    float peakDb = dbFromLinear(peak);

    // Attack smoothing.
    if (peakDb > currentDb_) {
        currentDb_ = attackCoef_ * currentDb_ + (1.0f - attackCoef_) * peakDb;
    }
    // IEC return-time release.
    else {
        currentDb_ = peakDb + (currentDb_ - peakDb) * returnCoef_;
    }

    if (currentDb_ > peakHoldDb_) {
        peakHoldDb_ = currentDb_;
    }

    clip_ = localClip;
}

MeterReading DINScale::getReading() const {
    MeterReading reading;
    reading.perChannel.push_back(currentDb_);
    reading.maxLevelDb = currentDb_;
    reading.peakHoldDb = peakHoldDb_;
    reading.clip = clip_;
    reading.settled = true;
    return reading;
}

void DINScale::reset() {
    currentDb_ = -144.0f;
    peakHoldDb_ = -144.0f;
    clip_ = false;
}

MeterConfig DINScale::getConfig() const {
    return config_;
}

} // namespace ssa
