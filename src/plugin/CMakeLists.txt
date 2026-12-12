# JUCE Plugin Wrapper for ImmersiveSSA

set(JUCE_DIR "${CMAKE_SOURCE_DIR}/../third_party/JUCE")

if(NOT EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE not found at ${JUCE_DIR}. Please clone JUCE to third_party/JUCE")
endif()

# Skip examples and extras to reduce configure time
set(JUCE_BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
set(JUCE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

message(STATUS "Adding JUCE from ${JUCE_DIR}")
add_subdirectory("${JUCE_DIR}" JUCE)

message(STATUS "JUCE added successfully")

juce_add_plugin(ImmersiveSSA
    COMPANY_NAME "YOYH"
    BUNDLE_ID "com.yoyh.immersivessa"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    PLUGIN_MANUFACTURER_CODE Imsm
    PLUGIN_CODE Ssax
    # AU is the macOS-native format (Logic / Live / Studio One / Reaper); AAX is
    # deliberately absent — Pro Tools needs the AAX SDK and PACE signing.
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "ImmersiveSSA"
    VERSION 0.9.0
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD TRUE
)

target_sources(ImmersiveSSA
    PRIVATE
        PluginProcessor.cpp
        PluginEditor.cpp
        PushSwitch.cpp
        HelpPanel.cpp
)

target_include_directories(ImmersiveSSA
    PRIVATE
        ${CMAKE_SOURCE_DIR}
)

target_compile_definitions(ImmersiveSSA
    PUBLIC
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(ImmersiveSSA
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_extra
        ssa_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
