cmake_minimum_required(VERSION 3.22)

# =============================================================================
# YOUR PLUGIN'S IDENTITY: the one place to change its name and codes.
#
#   project(...)               Must match this plugin's folder name exactly.
#                              Letters and numbers only, no spaces.
#   COMPANY_NAME               Shown in the DAW's plugin list.
#   PLUGIN_MANUFACTURER_CODE   4 characters: one capital then 3 lowercase
#                              letters, e.g. Qzrk. Make it up; don't reuse
#                              someone else's.
#   PLUGIN_CODE                4 characters, same rule, different per plugin.
#                              Two plugins with the same pair of codes will
#                              clash in a DAW.
#   PRODUCT_NAME               The name you see in the DAW. Spaces are fine.
#   BUNDLE_ID                  com.yourcompany.pluginname, lowercase.
# =============================================================================
project(StarterEffect VERSION 0.1.0)

include(${CMAKE_CURRENT_SOURCE_DIR}/../../juce-setup.cmake)

juce_add_plugin(${PROJECT_NAME}
    COMPANY_NAME             "Your Company"
    PLUGIN_MANUFACTURER_CODE Ycmp
    PLUGIN_CODE              Stfx
    PRODUCT_NAME             "Starter Effect"
    BUNDLE_ID                "com.yourcompany.startereffect"
    FORMATS                  AU VST3 Standalone
    IS_SYNTH                 FALSE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    COPY_PLUGIN_AFTER_BUILD  ${PLUGIN_AUTO_INSTALL}
)
# =============================================================================

target_sources(${PROJECT_NAME} PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(${PROJECT_NAME} PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(${PROJECT_NAME}
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Tests: run them with ctest from the build folder.
enable_testing()
add_subdirectory(tests)
