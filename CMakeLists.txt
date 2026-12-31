cmake_minimum_required(VERSION 3.22)
project(AtraniumMetalEQ VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(JUCE_DIR "" CACHE PATH "Optional path to a local JUCE checkout (version 8.0.8 recommended)")
if(JUCE_DIR)
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/juce")
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/vendor/JUCE/CMakeLists.txt")
    add_subdirectory(vendor/JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.8 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()
juce_add_plugin(AtraniumMetalEQ
    COMPANY_NAME "Atranium"
    BUNDLE_ID com.atranium.metaleqpro
    PLUGIN_MANUFACTURER_CODE Atrn
    PLUGIN_CODE AmEq
    FORMATS VST3
    PRODUCT_NAME "Atranium Metal EQ Pro"
    VST3_CATEGORIES Fx EQ
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)
juce_generate_juce_header(AtraniumMetalEQ)
target_sources(AtraniumMetalEQ PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(AtraniumMetalEQ PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(AtraniumMetalEQ PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
add_executable(CoreTests Tests/CoreTests.cpp)
enable_testing()
add_test(NAME EQCore COMMAND CoreTests)
