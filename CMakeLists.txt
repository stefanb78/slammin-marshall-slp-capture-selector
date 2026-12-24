cmake_minimum_required(VERSION 3.24)

project(SlamminMarshallSLPCaptureSelector
    VERSION 0.1.0
    DESCRIPTION "SLAMMIN' MARSHALL SLP NAM capture selector VST3"
    LANGUAGES CXX
)

option(SLAMMIN_BUILD_PLUGIN "Build the VST3 plug-in" ON)
option(SLAMMIN_FETCH_JUCE "Fetch JUCE from upstream when not supplied" OFF)

if(NOT SLAMMIN_BUILD_PLUGIN)
    message(STATUS "Plug-in build disabled; configure-only mode.")
    return()
endif()

if(SLAMMIN_FETCH_JUCE)
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.12
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
elseif(NOT TARGET juce::juce_audio_utils)
    message(FATAL_ERROR
        "JUCE is not available. Set SLAMMIN_FETCH_JUCE=ON or provide JUCE "
        "with add_subdirectory()/CMAKE_PREFIX_PATH. JUCE is not vendored in this scaffold."
    )
endif()

juce_add_plugin(SlamminMarshallSLPCaptureSelector
    COMPANY_NAME "SLAMMIN Audio"
    BUNDLE_ID "audio.slammin.marshall.slp.capture-selector"
    PLUGIN_MANUFACTURER_CODE Slmn
    PLUGIN_CODE Sls1
    FORMATS VST3
    PRODUCT_NAME "SLAMMIN' MARSHALL SLP – CAPTURE SELECTOR"
    DESCRIPTION "NAM capture selector for the SLAMMIN' MARSHALL SLP power amp"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

target_sources(SlamminMarshallSLPCaptureSelector PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/CaptureCatalog.cpp
)

target_include_directories(SlamminMarshallSLPCaptureSelector PRIVATE Source)

target_compile_features(SlamminMarshallSLPCaptureSelector PRIVATE cxx_std_20)

target_compile_definitions(SlamminMarshallSLPCaptureSelector PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(SlamminMarshallSLPCaptureSelector PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

# TODO: Add pinned NeuralAmpModelerCore target and its required dependencies.
# Do not replace this with approximate/custom DSP: genuine NAM inference is a
# release requirement.
