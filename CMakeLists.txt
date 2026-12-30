cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
file(STRINGS VERSION OSMIA_VERSION)
project(Osmia VERSION ${OSMIA_VERSION} LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")      # laeuft ohne nachinstallierte Laufzeit
  add_compile_options(/utf-8 /bigobj)
endif()

set(JUCE_DIR "${CMAKE_SOURCE_DIR}/JUCE" CACHE PATH "JUCE-Ordner")
if(EXISTS "${JUCE_DIR}/CMakeLists.txt")
  add_subdirectory(${JUCE_DIR} JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.10 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

set(FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND FORMATS AU)
endif()

juce_add_plugin(Osmia
  COMPANY_NAME "Osmia Audio" BUNDLE_ID audio.osmia.synth
  PLUGIN_MANUFACTURER_CODE Osau PLUGIN_CODE Osm1
  FORMATS ${FORMATS} PRODUCT_NAME "Osmia"
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE
  VST3_CATEGORIES Instrument Synth AU_MAIN_TYPE kAudioUnitType_MusicDevice
  COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(OsmiaData HEADER_NAME OsmiaData.h NAMESPACE OsmiaData SOURCES Fonts/OsmiaSans-Regular.ttf Fonts/OsmiaSans-Bold.ttf)
set_target_properties(OsmiaData PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_sources(Osmia PRIVATE Source/Plugin.cpp Source/Editor.cpp)
target_compile_definitions(Osmia PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Osmia PRIVATE OsmiaData juce::juce_audio_utils juce::juce_audio_formats juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

if(OSMIA_TESTS)
  juce_add_console_app(OsmiaTest PRODUCT_NAME OsmiaTest)
  target_sources(OsmiaTest PRIVATE Tests/Snapshots.cpp)
  if(MSVC)
    target_link_options(OsmiaTest PRIVATE /STACK:16777216)      # das Testprogramm haelt viele Plugins zugleich im Stapel, Windows gibt sonst nur 1 MB
  endif()
  target_link_libraries(OsmiaTest PRIVATE Osmia juce::juce_audio_utils juce::juce_audio_formats juce::juce_dsp)
endif()
