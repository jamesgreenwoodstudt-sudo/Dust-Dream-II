cmake_minimum_required(VERSION 3.22)

# Universal binary so it runs natively on Apple Silicon and Intel Macs
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)

project(DustDream VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Use a local JUCE checkout if you already have one (cmake -DJUCE_DIR=/path/to/JUCE),
# otherwise download it automatically.
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.8
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(NOT DEFINED DD_FORMATS)
    set(DD_FORMATS AU VST3 Standalone)
endif()

juce_add_plugin(DustDream
    COMPANY_NAME "Dust"
    PRODUCT_NAME "Dust Dream"
    BUNDLE_ID "com.dust.dustdream"
    PLUGIN_MANUFACTURER_CODE Dust
    PLUGIN_CODE DDrm
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Synth
    FORMATS ${DD_FORMATS})

target_sources(DustDream PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(DustDream PRIVATE Source)

target_compile_definitions(DustDream PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

if(DEFINED DD_EXTRA_DEFS)
    target_compile_definitions(DustDream PUBLIC ${DD_EXTRA_DEFS})
endif()

target_link_libraries(DustDream
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Optional headless test of the plugin classes (not needed for normal builds)
if(DD_BUILD_TESTS)
    juce_add_console_app(DustDreamTest PRODUCT_NAME "DustDreamTest")
    target_sources(DustDreamTest PRIVATE Tests/plugin_test.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(DustDreamTest PRIVATE Source)
    target_compile_definitions(DustDreamTest PRIVATE
        JucePlugin_Name="Dust Dream" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(DustDreamTest PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
