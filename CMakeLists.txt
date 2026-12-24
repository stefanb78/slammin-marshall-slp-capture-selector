cmake_minimum_required(VERSION 3.24)
project(SlamminMarshallSLPCaptureSelector VERSION 0.2.0 LANGUAGES CXX)

include(FetchContent)

option(SLAMMIN_FETCH_JUCE "Fetch JUCE from upstream" ON)
option(SLAMMIN_FETCH_NAMCORE "Fetch official NeuralAmpModelerCore" ON)
option(SLAMMIN_BUILD_PLUGIN "Build the VST3 plug-in" ON)
option(SLAMMIN_BUILD_TESTS "Build the capture catalog tests" ON)

if(SLAMMIN_BUILD_TESTS)
    enable_testing()
    add_executable(CaptureCatalogTests
        Tests/CaptureCatalogTests.cpp
        Source/CaptureCatalog.cpp
    )
    target_include_directories(CaptureCatalogTests PRIVATE Source)
    target_compile_features(CaptureCatalogTests PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(CaptureCatalogTests PRIVATE /UNDEBUG)
    else()
        target_compile_options(CaptureCatalogTests PRIVATE -UNDEBUG)
    endif()
    add_test(NAME CaptureCatalogTests COMMAND CaptureCatalogTests)
endif()

if(NOT SLAMMIN_BUILD_PLUGIN)
    return()
endif()

if(SLAMMIN_FETCH_JUCE)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.12
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
elseif(NOT TARGET juce::juce_audio_utils)
    message(FATAL_ERROR "JUCE is required. Enable SLAMMIN_FETCH_JUCE or provide JUCE as a CMake package.")
endif()

if(SLAMMIN_FETCH_NAMCORE)
    # Fetch the official Core tag, including its pinned Eigen and AudioDSPTools
    # submodules. Core's own top-level CMake builds developer tools; this
    # project builds a small static library from its actual NAM implementation.
    FetchContent_Declare(
        NAMCore
        GIT_REPOSITORY https://github.com/sdatkinson/NeuralAmpModelerCore.git
        GIT_TAG v0.6.2
        GIT_SHALLOW TRUE
        GIT_SUBMODULES "Dependencies/eigen;Dependencies/AudioDSPTools"
        GIT_SUBMODULES_RECURSE FALSE
    GIT_PROGRESS TRUE
        SOURCE_SUBDIR _external_core_sources_only
    )
    FetchContent_MakeAvailable(NAMCore)

    file(GLOB_RECURSE NAM_CORE_SOURCES CONFIGURE_DEPENDS
        "${namcore_SOURCE_DIR}/NAM/*.cpp"
    )
    if(NOT NAM_CORE_SOURCES)
        message(FATAL_ERROR "The NeuralAmpModelerCore source tree was not populated.")
    endif()

    add_library(NAMCore STATIC ${NAM_CORE_SOURCES})
    target_compile_features(NAMCore PUBLIC cxx_std_20)
    target_include_directories(NAMCore PUBLIC
        "${namcore_SOURCE_DIR}"
        "${namcore_SOURCE_DIR}/NAM"
        "${namcore_SOURCE_DIR}/Dependencies/eigen"
        "${namcore_SOURCE_DIR}/Dependencies/nlohmann"
        "${namcore_SOURCE_DIR}/Dependencies/AudioDSPTools"
    )
    target_compile_definitions(NAMCore PUBLIC
        NAM_SAMPLE_FLOAT=1
        NOMINMAX
        WIN32_LEAN_AND_MEAN
    )
    if(MSVC)
        target_compile_options(NAMCore PRIVATE /O2 /EHsc)
    endif()

    if(SLAMMIN_BUILD_TESTS)
        add_executable(NAMModelSmokeTest Tests/NAMModelSmokeTest.cpp)
        target_link_libraries(NAMModelSmokeTest PRIVATE NAMCore)
        target_compile_features(NAMModelSmokeTest PRIVATE cxx_std_20)
    endif()
else()
    message(FATAL_ERROR "The real NAM inference engine is mandatory; SLAMMIN_FETCH_NAMCORE must remain ON.")
endif()

juce_add_plugin(SlamminMarshallSLPCaptureSelector
    COMPANY_NAME "SLAMMIN Audio"
    BUNDLE_ID "audio.slammin.marshall.slp.capture-selector"
    PLUGIN_MANUFACTURER_CODE Slmn
    PLUGIN_CODE Sls1
    FORMATS VST3
    PRODUCT_NAME "SLAMMIN MARSHALL SLP Capture Selector"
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
    NAMCore
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
