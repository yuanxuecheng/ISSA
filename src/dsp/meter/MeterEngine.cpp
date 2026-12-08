#include "meter/MeterEngine.h"

#include "meter/scales/BBCScale.h"
#include "meter/scales/DBFS10msScale.h"
#include "meter/scales/DINScale.h"
#include "meter/scales/LUFSMomentaryScale.h"
#include "meter/scales/RMSScale.h"
#include "meter/scales/SamplePeakScale.h"
#include "meter/scales/TruePeakScale.h"
#include "meter/scales/VUScale.h"

#include <algorithm>
#include <limits>

namespace ssa {

namespace {

std::unique_ptr<IMeterScale> createScaleForConfig(const MeterConfig& config) {
    switch (config.scale.type) {
        case MeterScale::SamplePeak:
            return std::make_unique<SamplePeakScale>(config);
        case MeterScale::TruePeak:
            return std::make_unique<TruePeakScale>(config);
        case MeterScale::VU:
            return std::make_unique<VUScale>(config);
        case MeterScale::RMS:
            return std::make_unique<RMSScale>(config);
        case MeterScale::LUFSMomentary:
            return std::make_unique<LUFSMomentaryScale>(config);
        case MeterScale::DIN:
            return std::make_unique<DINScale>(config);
        case MeterScale::BBC:
            return std::make_unique<BBCScale>(config);
        case MeterScale::DBFS10ms:
            return std::make_unique<DBFS10msScale>(config);
    }
    return std::make_unique<SamplePeakScale>(config);
}

} // namespace

MeterEngine::MeterEngine(const MeterConfig& config)
    : config_(config) {
    rebuildScales();
}

void MeterEngine::setConfig(const MeterConfig& config) {
    config_ = config;
    rebuildScales();
}

void MeterEngine::prepare(double sampleRate, int blockSize, int numChannels) {
    numChannels_ = std::max(1, numChannels);
    scales_.clear();
    for (int i = 0; i < numChannels_; ++i) {
        scales_.emplace_back(createScaleForConfig(config_));
        scales_.back()->prepare(sampleRate, blockSize);
    }
}

void MeterEngine::process(const float* data, int numChannels, int numSamples) {
    if (numChannels <= 0 || numSamples <= 0 || data == nullptr) return;

    if (numChannels == 1 && static_cast<int>(scales_.size()) == 1) {
        scales_[0]->process(data, numSamples);
        return;
    }

    std::vector<float> channelBuffer(numSamples);
    for (int ch = 0; ch < numChannels; ++ch) {
        if (ch >= static_cast<int>(scales_.size())) break;
        for (int i = 0; i < numSamples; ++i) {
            channelBuffer[i] = data[i * numChannels + ch];
        }
        scales_[ch]->process(channelBuffer.data(), numSamples);
    }
}

void MeterEngine::reset() {
    for (auto& scale : scales_) {
        scale->reset();
    }
}

MeterReading MeterEngine::getReading() const {
    MeterReading aggregate;
    aggregate.maxLevelDb = -144.0f;
    aggregate.peakHoldDb = -144.0f;
    aggregate.clip = false;
    aggregate.settled = true;

    for (const auto& scale : scales_) {
        MeterReading r = scale->getReading();
        if (!r.perChannel.empty()) {
            aggregate.perChannel.push_back(r.perChannel.front());
            aggregate.maxLevelDb = std::max(aggregate.maxLevelDb, r.maxLevelDb);
            aggregate.peakHoldDb = std::max(aggregate.peakHoldDb, r.peakHoldDb);
            aggregate.clip = aggregate.clip || r.clip;
            aggregate.settled = aggregate.settled && r.settled;
        }
    }

    return aggregate;
}

MeterConfig MeterEngine::getConfig() const {
    return config_;
}

void MeterEngine::rebuildScales() {
    scales_.clear();
    scales_.emplace_back(createScaleForConfig(config_));
}

} // namespace ssa
