#pragma once

#include <string>
#include <vector>

namespace ssa {

// Which built-in surround format a host bus is presenting.
enum class SurroundFormat
{
    Layout51,   // 6 channels   L R C LFE Ls Rs
    Layout71,   // 8 channels   L R C LFE Lss Rss Lsr Rsr
    Layout514,  // 10 channels  L R C LFE Ls Rs Tfl Tfr Trl Trr
    Layout712,  // 10 channels  L R C LFE Lss Rss Lsr Rsr Tsl Tsr
    Layout714   // 12 channels  L R C LFE Lss Rss Lsr Rsr Tfl Tfr Trl Trr
};

// The order in which the host actually hands the bus slots over.
//
// Native
//   VST3 speaker arrangement / ITU order. Also what REAPER delivers for a
//   plain "discrete" multichannel VST3 track (that is why the id list of a
//   discrete bus is indexed purely by channel count).
//
// JuceCanonical
//   The order of AudioChannelSet::getTypeOfChannel (i). JUCE's VST3 and AU
//   wrappers remap host buffers into this order for every *named* layout
//   (ChannelMapping / ChannelRemapper), and it is NOT the ITU order for 7.1.4:
//   leftSurroundRear / rightSurroundRear are enum 20/21 and therefore sort
//   after the height channels (13..18), so a 7.1.4 named bus arrives as
//   L R C LFE Lss Rss Tfl Tfr Trl Trr Lsr Rsr.
//
// LogicAU
//   What Logic Pro hands an AU v2 plug-in on Apple Silicon. Logic does not
//   use the Atmos "A" layout order for its surround buses: CoreAudio documents
//   Logic's own "B" orders (kAudioChannelLayoutTag_Logic_Atmos_7_1_4_B =
//   (202<<16)|12  ->  L R Rls Rrs Ls Rs C LFE Vhl Vhr Ltr Rtr, and
//   kAudioChannelLayoutTag_Logic_5_1_B = MPEG_5_1_B etc. in
//   CoreAudioBaseTypes.h). On top of that the JUCE AU wrapper cannot set a
//   channel layout (the bus ignores layouts) and remaps with its fixed Atmos
//   "A" table, which moves C / LFE from slots 6 / 7 to 10 / 11 for 7.1.4.
//   The lists below are the final slot order the plug-in sees in processBlock:
//     7.1.4: L R Lsr Rsr Lss Rss Tfl Tfr Trl Trr C LFE
//     7.1.2: L R Lsr Rsr Lss Rss C LFE Tsl Tsr     (10-ch AU bus is discrete,
//            so it passes through without the wrapper remap)
//     5.1.4: L R Ls Rs C LFE Tfl Tfr Trl Trr
//     7.1:   L R Lss Rss Lsr Rsr C LFE
//     5.1:   L R Ls Rs C LFE
enum class ChannelOrder
{
    Native,
    JuceCanonical,
    LogicAU
};

// Returns the engine channel id ("L", "R", "C", "LFE", "Lss", ...) for every
// bus slot, index 0 = first slot of the host buffer.
inline std::vector<std::string> channelIdsForFormat (SurroundFormat fmt, ChannelOrder order)
{
    const bool logic = (order == ChannelOrder::LogicAU);

    switch (fmt)
    {
        case SurroundFormat::Layout714:
            if (logic)
                return { "L", "R", "Lsr", "Rsr", "Lss", "Rss", "Tfl", "Tfr", "Trl", "Trr", "C", "LFE" };
            if (order == ChannelOrder::JuceCanonical)
                return { "L", "R", "C", "LFE", "Lss", "Rss", "Tfl", "Tfr", "Trl", "Trr", "Lsr", "Rsr" };
            return { "L", "R", "C", "LFE", "Lss", "Rss", "Lsr", "Rsr", "Tfl", "Tfr", "Trl", "Trr" };

        case SurroundFormat::Layout712:
            if (logic)
                return { "L", "R", "Lsr", "Rsr", "Lss", "Rss", "C", "LFE", "Tsl", "Tsr" };
            return { "L", "R", "C", "LFE", "Lss", "Rss", "Lsr", "Rsr", "Tsl", "Tsr" };

        case SurroundFormat::Layout514:
            if (logic)
                return { "L", "R", "Ls", "Rs", "C", "LFE", "Tfl", "Tfr", "Trl", "Trr" };
            return { "L", "R", "C", "LFE", "Ls", "Rs", "Tfl", "Tfr", "Trl", "Trr" };

        case SurroundFormat::Layout71:
            if (logic)
                return { "L", "R", "Lss", "Rss", "Lsr", "Rsr", "C", "LFE" };
            return { "L", "R", "C", "LFE", "Lss", "Rss", "Lsr", "Rsr" };

        case SurroundFormat::Layout51:
        default:
            if (logic)
                return { "L", "R", "Ls", "Rs", "C", "LFE" };
            return { "L", "R", "C", "LFE", "Ls", "Rs" };
    }
}

// Fallback format for a bus whose layout we cannot name (a discrete bus, or a
// multichannel set that is not one of the built-ins): keyed by channel count.
// 10 channels are ambiguous (5.1.4 and 7.1.2 both have ten); Logic's AU bus
// arrives discrete at 10 channels, and in Logic that is a 7.1.2 layout far more
// often than a 5.1.4 one, so Logic gets 7.1.2 while every other host keeps the
// historical 5.1.4 reading.
inline SurroundFormat formatForChannelCount (int channels, bool logicAu)
{
    switch (channels)
    {
        case 12: return SurroundFormat::Layout714;
        case 10: return logicAu ? SurroundFormat::Layout712 : SurroundFormat::Layout514;
        case 8:  return SurroundFormat::Layout71;
        case 6:
        default: return SurroundFormat::Layout51;
    }
}

} // namespace ssa