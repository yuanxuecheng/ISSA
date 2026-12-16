#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "UiFonts.h"

#include "dsp/router/ChannelOrder.h"

#include <utility>

namespace ssa {

namespace {

// Logic Pro does not hand AU v2 plug-ins the CoreAudio "A" channel order of a
// surround layout: it uses its own "B" order (L R rears sides C LFE tops, see
// kAudioChannelLayoutTag_Logic_Atmos_7_1_4_B / kAudioChannelLayoutTag_Logic_5_1_B
// in CoreAudioBaseTypes.h). JUCE's AU wrapper cannot negotiate a named channel
// layout with Logic (our bus ignores layouts) and remaps with its fixed Atmos
// "A" table, and the plug-in therefore sees Logic's B order shifted by that
// table (see ChannelOrder.h for the resulting per-format slot lists).
//
// The difference is observed on Apple Silicon builds; the Intel slice keeps the
// plain JUCE order, so gate on the architecture too.
bool isLogicAuOnArm()
{
   #if JUCE_MAC && JUCE_ARM
    const juce::PluginHostType host;
    return host.isLogic()
        && juce::PluginHostType::getPluginLoadedAs() == juce::AudioProcessor::wrapperType_AudioUnit;
   #else
    return false;
   #endif
}

} // namespace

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

    // The engine identifies channels by id (L, R, C, LFE, Lss ...), so the id
    // list has to match the order in which the host actually fills the buffer
    // of this bus. That order depends on both the layout and the host:
    //   * a named layout is remapped by JUCE (VST3 and AU wrappers) into the
    //     AudioChannelSet::getTypeOfChannel (i) order, which for 7.1.4 puts the
    //     height channels before Lsr/Rsr;
    //   * a plain discrete bus (REAPER's multichannel VST3 tracks, and Logic's
    //     10-channel AU bus after a surround-format change) is passed through
    //     untouched, so it is indexed by channel count (VST3 / ITU order);
    //   * Logic Pro on Apple Silicon uses its own surround channel order
    //     instead of the Atmos "A" order (ChannelOrder.h has the details).
    const juce::SpinLock::ScopedLockType sl (m_snapshotLock);

    const int channels = layout.size();
    const bool logicAu = isLogicAuOnArm();

    if (channels <= 0) {
        m_channelConfig = MultichannelRouter::buildDefaultConfig51();
        m_busChannelIds = channelIdsForFormat(SurroundFormat::Layout51, ChannelOrder::Native);
        return;
    }

    const bool discrete = (layout == ACS::discreteChannels(channels));

    SurroundFormat fmt;
    if (layout == ACS::create7point1point4())      fmt = SurroundFormat::Layout714;
    else if (layout == ACS::create7point1point2()) fmt = SurroundFormat::Layout712;
    else if (layout == ACS::create5point1point4()) fmt = SurroundFormat::Layout514;
    else if (layout == ACS::create7point1())       fmt = SurroundFormat::Layout71;
    else if (layout == ACS::create5point1())       fmt = SurroundFormat::Layout51;
    else                                           fmt = formatForChannelCount(channels, logicAu);

    const ChannelOrder order = logicAu ? ChannelOrder::LogicAU
                                       : (discrete ? ChannelOrder::Native
                                                   : ChannelOrder::JuceCanonical);

    switch (fmt) {
        case SurroundFormat::Layout714: m_channelConfig = MultichannelRouter::buildDefaultConfig714(); break;
        case SurroundFormat::Layout712: m_channelConfig = MultichannelRouter::buildDefaultConfig712(); break;
        case SurroundFormat::Layout514: m_channelConfig = MultichannelRouter::buildDefaultConfig514(); break;
        case SurroundFormat::Layout71:  m_channelConfig = MultichannelRouter::buildDefaultConfig71();  break;
        case SurroundFormat::Layout51:
        default:                        m_channelConfig = MultichannelRouter::buildDefaultConfig51();  break;
    }

    m_busChannelIds = channelIdsForFormat(fmt, order);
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
