#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <string>
#include <vector>

#include "dsp/common/ChannelConfig.h"
#include "dsp/common/SpatialData2D.h"
#include "dsp/router/MultichannelRouter.h"
#include "dsp/ssa/MiddleEngine.h"
#include "dsp/ssa/TopEngine.h"

namespace ssa {

class PluginEditor;

// Analyser host wrapper: maps the DAW bus layout onto one of the built-in
// channel configurations, runs the 2D SSA engines and exposes the results to
// the editor. Audio passes through untouched.
class PluginProcessor : public juce::AudioProcessor
{
public:
    PluginProcessor();
    ~PluginProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // Accessors for GUI
    const SpatialData2D& getMiddleData() const { return m_middleData; }
    const SpatialData2D& getTopData() const { return m_topData; }
    const ChannelConfig& getChannelConfig() const { return m_channelConfig; }

private:
    // Pick the channel configuration and the bus -> channel-id mapping that
    // matches the host's actual bus layout.
    void applyBusLayout(const juce::AudioChannelSet& inputLayout);
    void rebuildEngines();

    ChannelConfig m_channelConfig;
    std::vector<std::string> m_busChannelIds;

    std::unique_ptr<MiddleEngine> m_middleEngine;
    std::unique_ptr<TopEngine> m_topEngine;

    SpatialData2D m_middleData;
    SpatialData2D m_topData;

    std::vector<const float*> m_channelPtrs;
    std::vector<std::string> m_channelIds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginProcessor)
};

} // namespace ssa
