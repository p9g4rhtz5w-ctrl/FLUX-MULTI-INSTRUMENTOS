cmake_minimum_required(VERSION 3.22)
project(FLUX VERSION 0.5.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(MSVC)
  add_compile_options(/utf-8)   # los nombres en espanol estan en UTF-8
endif()

# JUCE: usa una copia local (-DJUCE_DIR=...) o la descarga.
set(JUCE_DIR "" CACHE PATH "Carpeta local de JUCE 8")
if(JUCE_DIR)
  add_subdirectory(${JUCE_DIR} juce)
else()
  include(FetchContent)
  FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                       GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(juce)
endif()

juce_add_plugin(FLUX
  PRODUCT_NAME "FLUX"
  COMPANY_NAME "DJ Nelson El Nino"
  PLUGIN_MANUFACTURER_CODE DjNn
  PLUGIN_CODE Flux
  FORMATS VST3
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  VST3_CATEGORIES Instrument Synth
  COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(FluxAssets SOURCES
  Assets/guitar_hero.png Assets/guitar_thumb.png Assets/amp.png
  Assets/cab.png Assets/mic.png Assets/crown.png
  Assets/cat_bass.jpg Assets/cat_keys.jpg Assets/cat_lead.jpg Assets/cat_pad.jpg Assets/cat_pluck.jpg Assets/cat_brass.jpg Assets/cat_fx.jpg Assets/cat_arp.jpg Assets/cat_vocal.jpg Assets/cat_organ.jpg
  Assets/cat_pulsada.jpg Assets/cat_frotada.jpg Assets/cat_bambu.jpg Assets/cat_marimba.jpg
  Assets/cat_percusion.jpg Assets/cat_loops.jpg)

target_sources(FLUX PRIVATE
  Source/PluginProcessor.cpp Source/PluginEditor.cpp
  Source/Audio/SynthEngine.cpp Source/Audio/Presets.cpp
  Source/Audio/PresetsExtra.cpp Source/Audio/PresetsOrgan.cpp Source/Audio/PresetsWorld.cpp Source/Audio/SampleBank.cpp Source/Audio/Effects.cpp
  Source/UI/PianoRoll.cpp Source/UI/Pages.cpp
  Source/UI/Theme.cpp Source/UI/TopBar.cpp Source/UI/BrowserArea.cpp
  Source/UI/Sphere.cpp Source/UI/Rack.cpp Source/UI/LowerArea.cpp
  Source/UI/Keyboard.cpp Source/UI/PresetList.cpp)

target_compile_definitions(FLUX PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(FLUX
  PRIVATE FluxAssets juce::juce_audio_processors juce::juce_audio_formats juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

option(FLUX_TESTS "Compilar prueba automatica" ON)
if(FLUX_TESTS)
  add_executable(FluxTest Tests/FluxTest.cpp)
  target_link_libraries(FluxTest PRIVATE FLUX)
  target_include_directories(FluxTest PRIVATE $<TARGET_PROPERTY:FLUX,INCLUDE_DIRECTORIES>)
  target_compile_definitions(FluxTest PRIVATE $<TARGET_PROPERTY:FLUX,COMPILE_DEFINITIONS>)
endif()
