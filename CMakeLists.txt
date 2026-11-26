cmake_minimum_required(VERSION 3.22)
project(CrushStudio VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.4
  GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(CrushStudio
  COMPANY_NAME "Perso"
  PLUGIN_MANUFACTURER_CODE Pers
  PLUGIN_CODE Crsh
  FORMATS VST3
  PRODUCT_NAME "CrushStudio"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  VST3_CATEGORIES Fx)

target_sources(CrushStudio PRIVATE
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp)

target_compile_definitions(CrushStudio PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(CrushStudio
  PRIVATE juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags)
