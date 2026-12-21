cmake_minimum_required(VERSION 3.22)
project(NocturnFX VERSION 0.3.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(NocturnFX
    COMPANY_NAME "Nocturn Audio"
    BUNDLE_ID "audio.nocturn.fx"
    PLUGIN_MANUFACTURER_CODE Nctr
    PLUGIN_CODE Nfx1
    PRODUCT_NAME "NOCTURN FX"
    FORMATS VST3
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(NocturnFX PRIVATE Source/Processor.cpp Source/Editor.cpp)
target_compile_definitions(NocturnFX PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(NocturnFX PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags)

set(photos)
foreach(i RANGE 0 23)
    if(i LESS 10)
        set(number "0${i}")
    else()
        set(number "${i}")
    endif()
    set(photo "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Generated/photo${number}.jpg")
    if(NOT EXISTS "${photo}")
        message(FATAL_ERROR "Prepare the artwork first: python Tools/prepare_artwork.py")
    endif()
    list(APPEND photos "${photo}")
endforeach()
juce_add_binary_data(NocturnPhotoData NAMESPACE NocturnPhotos SOURCES ${photos})
target_link_libraries(NocturnFX PRIVATE NocturnPhotoData)

enable_testing()
add_executable(NocturnDspTests Tests/DspTest.cpp)
target_include_directories(NocturnDspTests PRIVATE Source)
target_compile_definitions(NocturnDspTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(NocturnDspTests PRIVATE juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags)
add_test(NAME NocturnDspTests COMMAND NocturnDspTests)
