#pragma once

#include <juce_graphics/juce_graphics.h>

namespace ssa {

// The interface is bilingual: Chinese captions next to Latin IDs and numbers,
// so one face has to carry both. Windows has Microsoft YaHei UI, macOS ships
// PingFang SC; both cover GB18030 well enough for the short labels used here.
// Anything else (CI containers, Linux desktops) falls back to Noto Sans CJK.
inline const char* uiSansName()
{
   #if JUCE_MAC
    return "PingFang SC";
   #elif JUCE_WINDOWS
    return "Microsoft YaHei UI";
   #else
    return "Noto Sans CJK SC";
   #endif
}

// Fixed-width face for the LED numerals: Menlo on macOS, Consolas on Windows.
// Neither is guaranteed off those two platforms, so the caller gets a plain
// monospaced default there rather than a silent substitution to a proportional
// face (which would make the readout digits jump).
inline const char* uiMonoName()
{
   #if JUCE_MAC
    return "Menlo";
   #elif JUCE_WINDOWS
    return "Consolas";
   #else
    return "DejaVu Sans Mono";
   #endif
}

inline juce::Font uiSans (float height, int style = juce::Font::plain)
{
    return juce::Font (juce::FontOptions (uiSansName(), height, style));
}

inline juce::Font uiMono (float height, int style = juce::Font::plain)
{
    return juce::Font (juce::FontOptions (uiMonoName(), height, style));
}

} // namespace ssa
