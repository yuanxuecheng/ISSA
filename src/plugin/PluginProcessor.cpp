#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "UiFonts.h"

#include <utility>

namespace ssa {

PluginProcessor::PluginProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::create7point1point4(), true)
        .withOutput("Output", juce::AudioChannelSet::create7point1point4(), true))
{
    // The analysis labels in the UI are Chinese, so the default sans face has to
    // come from a family that actually carries CJK glyphs; JUCE's built-in
    // "Default Sans Serif" resolves to a Latin-only face on some installs and the
    // labels came out as mojibake-style placeholder boxes. uiSansName() picks the
    // native CJK UI face per platform (YaHei on Windows, PingFang on macOS), so a
    // macOS build does not silently fall back to a face without Chinese.
    juce::LookAndFeel::getDefaultLookAndFeel()
        .setDefaultSansSerifTypefaceName(uiSansName());

    applyBusLayout(juce::AudioChannelSet::create5point1point4());
    rebuildEngines();
}

PluginProcessor::~PluginProcessor() = default;

void PluginProcessor::applyBusLayout(const juce::AudioChannelSet& layout)
{
    using ACS = juce::AudioChannelSet;

    // The id list follows the bus channel order (ITU / VST3 convention), while
    // the engines map ids onto the layer configuration themselves. 12- and
    // 10-channel buses therefore keep their rear and height channels instead of
    // falling back to "Ch10"/"Ch11".
    const juce::SpinLock::ScopedLockType sl (m_snapshotLock);
    // Match the host layout exactly when it is a named one, otherwise fall back
    // to the channel count: Reaper hands over a discrete bus for multichannel
    // VST3 tracks, so the 7.1.4 arrangement arrives as "12 discrete channels"
    // and never compares equal to create7point1point4().
    const int channels = layout.size();

    if (layout == ACS::create7point1point4() || channels == 12) {
        m_channelConfig = MultichannelRouter::buildDefaultConfig714();
        m_busChannelIds = { "L", "R", "C", "LFE", "Lss", "Rss", "Lsr", "Rsr",
                            "Tfl", "Tfr", "Trl", "Trr" };
    } else if (layout == ACS::create5point1point4() || channels == 10) {
        m_channelConfig = MultichannelRouter::buildDefaultConfig514();
        m_busChannelIds = { "L", "R", "C", "LFE", "Ls", "Rs", "Tfl", "Tfr", "Trl", "Trr" };
    } else if (layout == ACS::create7point1() || channels == 8) {
        m_channelConfig = MultichannelRouter::buildDefaultConfig71();
        m_busChannelIds = { "L", "R", "C", "LFE", "Lss", "Rss", "Lsr", "Rsr" };
    } else {
        m_channelConfig = MultichannelRouter::buildDefaultConfig51();
        m_busChannelIds = { "L", "R", "C", "LFE", "Ls", "Rs" };
    }
}

void PluginProcessor::rebuildEngines()
{
    m_middleEngine.reset();
    m_topEngine.reset();

    if (auto it = m_channelConfig.layers.find("middle"); it != m_channelConfig.layers.end())
        m_middleEngine = std::make_unique<MiddleEngine>(it->second);

    if (auto it = m_channelConfig.layers.find("top"); it != m_channelConfig.layers.end())
        m_topEngine = std::make_unique<TopEngine>(it->second);

    {
        const juce::SpinLock::ScopedLockType sl (m_snapshotLock);
        m_middleData = SpatialData2D();
        m_topData = SpatialData2D();
    }
}

void PluginProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    (void)sampleRate;
    (void)samplesPerBlock;

    if (auto* inputBus = getBus(true, 0))
        applyBusLayout(inputBus->getCurrentLayout());

    rebuildEngines();
}

void PluginProcessor::releaseResources()
{
    m_middleEngine.reset();
    m_topEngine.reset();
}

bool PluginProcessor::tryGetSnapshot(SpatialData2D& middle, SpatialData2D& top) const
{
    const juce::SpinLock::ScopedTryLockType sl (m_snapshotLock);
    if (!sl.isLocked())
        return false;

    middle = m_middleData;
    top = m_topData;
    return true;
}

ChannelConfig PluginProcessor::getChannelConfigCopy() const
{
    const juce::SpinLock::ScopedLockType sl (m_snapshotLock);
    return m_channelConfig;
}

bool PluginProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainIn = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();

    if (mainIn != mainOut) return false;

    // Analyzers should stay usable on any discrete multichannel bus.
    return mainIn.size() >= 2;
}

void PluginProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    (void)midiMessages;

    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    if (numChannels == 0 || numSamples == 0) return;

    m_channelPtrs.resize(static_cast<size_t>(numChannels));
    m_channelIds.resize(static_cast<size_t>(numChannels));

    for (int ch = 0; ch < numChannels; ++ch) {
        m_channelPtrs[static_cast<size_t>(ch)] = buffer.getReadPointer(ch);
        m_channelIds[static_cast<size_t>(ch)] =
            (ch < static_cast<int>(m_busChannelIds.size()))
                ? m_busChannelIds[static_cast<size_t>(ch)]
                : ("Ch" + std::to_string(ch));
    }

    if (m_middleEngine != nullptr) {
        m_middleEngine->processBlock(m_channelPtrs, m_channelIds, static_cast<size_t>(numSamples));
        SpatialData2D data = m_middleEngine->getSpatialData();
        // tryEnter: never block the audio thread just to publish a frame the UI
        // will redraw in ~33 ms anyway.
        const juce::SpinLock::ScopedTryLockType sl (m_snapshotLock);
        if (sl.isLocked()) std::swap(m_middleData, data);
    }

    if (m_topEngine != nullptr) {
        m_topEngine->processBlock(m_channelPtrs, m_channelIds, static_cast<size_t>(numSamples));
        SpatialData2D data = m_topEngine->getSpatialData();
        const juce::SpinLock::ScopedTryLockType sl (m_snapshotLock);
        if (sl.isLocked()) std::swap(m_topData, data);
    }

    // Note: the spherical energy field (SphericalEnergyEngine) is intentionally
    // not computed here any more. 3D rendering will be provided by the Luminous
    // engine later on, so the per-block cost is not worth paying today.
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor(*this);
}

void PluginProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    (void)destData;
    // TODO: serialize the presentation settings once they become parameters.
}

void PluginProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    (void)data;
    (void)sizeInBytes;
    // TODO: deserialize the presentation settings.
}

} // namespace ssa

// This creates the plugin factory function
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ssa::PluginProcessor();
}
