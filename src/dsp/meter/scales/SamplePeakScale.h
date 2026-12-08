#pragma once

#include "meter/IMeterScale.h"

namespace ssa {

class SamplePeakScale : public IMeterScale {
public:
    explicit SamplePeakScale(const MeterConfig& config);

    void prepare(double sampleRate, int blockSize) override;
    void process(const float* data, int numSamples) override;
    MeterReading getReading() const override;
    void reset() override;
    MeterConfig getConfig() const override;

private:
    MeterConfig config_;
    double sampleRate_ = 48000.0;
    int blockSize_ = 1024;

    float currentDb_ = -144.0f;
    float peakHoldDb_ = -144.0f;
    bool clip_ = false;
    float releaseCoef_ = 0.0f;
};

} // namespace ssa
