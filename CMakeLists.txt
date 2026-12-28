cmake_minimum_required(VERSION 3.22)

project(ReverbEngine VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(APPLE)
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal macOS architectures" FORCE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "macOS deployment target" FORCE)
  set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "NO")
  set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED "NO")
  set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "")
endif()

option(REVERB_ENGINE_BUILD_PLUGIN "Build the JUCE plugin targets" ON)
option(REVERB_ENGINE_BUILD_TESTS "Build host-independent engine tests" ON)

set(REVERB_ENGINE_SOURCES
  Source/Engine/DelayLine.cpp
  Source/Engine/QuadLFO.cpp
  Source/Engine/FeedbackEQ.cpp
  Source/Engine/Modes.cpp
  Source/Engine/Engine.cpp
)

add_library(reverb_engine STATIC ${REVERB_ENGINE_SOURCES})
target_include_directories(reverb_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Source)
target_compile_features(reverb_engine PUBLIC cxx_std_20)

if(REVERB_ENGINE_BUILD_TESTS)
  enable_testing()
  add_executable(EngineTests Tests/EngineTests.cpp)
  target_link_libraries(EngineTests PRIVATE reverb_engine)
  add_test(NAME EngineTests COMMAND EngineTests)
endif()

if(REVERB_ENGINE_BUILD_PLUGIN)
  include(cmake/Dependencies.cmake)

  juce_add_plugin(ReverbEngine
    COMPANY_NAME "Dreamvine Music"
    BUNDLE_ID com.dreamvine.reverbengine
    PLUGIN_MANUFACTURER_CODE Drvn
    PLUGIN_CODE Dvsm
    FORMATS AU Standalone
    PRODUCT_NAME "Reverb Engine"
    PLUGIN_NAME "Reverb Engine"
    DESCRIPTION "Ambient delay and reverb"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    AU_SANDBOX_SAFE TRUE
    COPY_PLUGIN_AFTER_BUILD TRUE
    HARDENED_RUNTIME_ENABLED FALSE
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE
    VST3_CATEGORIES Fx Reverb
  )

  juce_generate_juce_header(ReverbEngine)

  target_sources(ReverbEngine
    PRIVATE
      Source/Plugin/PluginProcessor.cpp
      Source/Plugin/PluginEditor.cpp
      Source/Plugin/Parameters.cpp
      Source/Plugin/State.cpp
      Source/Plugin/MixLock.cpp
      Source/UI/EditorLayout.cpp
      Source/UI/MixLockButton.cpp
  )

  target_compile_definitions(ReverbEngine
    PUBLIC
      JUCE_WEB_BROWSER=0
      JUCE_USE_CURL=0
      JUCE_VST3_CAN_REPLACE_VST2=0
  )

  target_include_directories(ReverbEngine PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Source)

  target_link_libraries(ReverbEngine
    PRIVATE
      reverb_engine
      juce::juce_audio_utils
    PUBLIC
      juce::juce_recommended_config_flags
      juce::juce_recommended_lto_flags
      juce::juce_recommended_warning_flags
  )
endif()
