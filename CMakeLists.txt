cmake_minimum_required(VERSION 3.22)
project(NocturnFX VERSION 0.2.0 LANGUAGES C CXX)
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
target_sources(NocturnFX PRIVATE Source/Plugin.cpp Source/DSP.h Source/PhotoAssets.h)
target_compile_definitions(NocturnFX PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(NocturnFX PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags)

juce_add_binary_data(NocturnPhotoData NAMESPACE NocturnPhotos SOURCES
    Assets/photo00.jpg
    Assets/photo01.jpg
    Assets/photo02.jpg
    Assets/photo03.jpg
    Assets/photo04.jpg
    Assets/photo05.jpg
    Assets/photo06.jpg
    Assets/photo07.jpg
    Assets/photo08.jpg
    Assets/photo09.jpg
    Assets/photo10.jpg
    Assets/photo11.jpg
    Assets/photo12.jpg
    Assets/photo13.jpg
    Assets/photo14.jpg
    Assets/photo15.jpg
    Assets/photo16.jpg
    Assets/photo17.jpg
    Assets/photo18.jpg
    Assets/photo19.jpg
    Assets/photo20.jpg
    Assets/photo21.jpg
    Assets/photo22.jpg
    Assets/photo23.jpg
)
target_link_libraries(NocturnFX PRIVATE NocturnPhotoData)
