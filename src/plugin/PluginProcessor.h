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

    // Snapshot accessors for the GUI.
    //
    // The audio thread publishes the analysis results and the message thread
    // reads them, so the editor must never hold a reference into this object:
    // SpatialData2D owns a std::map, and a live reference read while the audio
    // thread assigns it is a heap-corrupting race (it crashed Reaper inside
    // std::_Tree). Both calls copy out under a spin lock instead.
    bool tryGetSnapshot(SpatialData2D& middle, SpatialData2D& top) const;
    ChannelConfig getChannelConfigCopy() const;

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

    // Guards m_middleData / m_topData / m_channelConfig / m_busChannelIds.
    // The audio thread only ever swaps or copies small members inside it; the
    // editor uses tryEnter and skips a frame rather than making audio wait.
    mutable juce::SpinLock m_snapshotLock;

    std::vector<const float*> m_channelPtrs;
    std::vector<std::string> m_channelIds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginProcessor)
};

} // namespace ssa
