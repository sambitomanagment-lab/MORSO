cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
project(Morso VERSION 0.9.0 LANGUAGES C CXX)
if(APPLE)
  enable_language(OBJCXX)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
option(MORSO_TESTS "Compila il programma di prova" OFF)

set(JUCE_PATH "" CACHE PATH "Copia locale di JUCE (facoltativa)")
if(JUCE_PATH)
  add_subdirectory("${JUCE_PATH}" JUCE EXCLUDE_FROM_ALL)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.9 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

set(FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND FORMATS AU)
endif()

juce_add_plugin(Morso
  COMPANY_NAME "Morso" BUNDLE_ID "com.morso.visualizer"
  PLUGIN_MANUFACTURER_CODE Mrso PLUGIN_CODE Mor1
  FORMATS ${FORMATS} PRODUCT_NAME "MORSO"
  IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  VST3_CATEGORIES Fx Analyzer AU_MAIN_TYPE kAudioUnitType_Effect
  MICROPHONE_PERMISSION_ENABLED TRUE MICROPHONE_PERMISSION_TEXT "Morso usa l'ingresso audio per muovere le forme."
  COPY_PLUGIN_AFTER_BUILD FALSE)

file(GLOB MORSO_DATA CONFIGURE_DEPENDS shaders/*.glsl assets/*.ttf assets/*.jpg core.json)
juce_add_binary_data(MorsoData SOURCES ${MORSO_DATA})

set(SRC Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Renderer.cpp Source/Screen.cpp)
if(APPLE)
  list(APPEND SRC Source/Screen_mac.mm)
  set(MORSO_FRAMEWORKS "-framework Cocoa" "-framework QuartzCore" "-framework IOSurface" "-framework CoreVideo" "-framework OpenGL")
endif()
set(DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_sources(Morso PRIVATE ${SRC})
target_compile_definitions(Morso PUBLIC ${DEFS})
target_link_libraries(Morso PRIVATE ${MORSO_FRAMEWORKS} MorsoData juce::juce_audio_utils juce::juce_audio_formats juce::juce_opengl
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(MORSO_TESTS)
  juce_add_gui_app(MorsoTest PRODUCT_NAME "MorsoTest")
  target_sources(MorsoTest PRIVATE test/Test.cpp ${SRC})
  if(APPLE)
    target_sources(MorsoTest PRIVATE test/Host_mac.mm)
  endif()
  target_compile_definitions(MorsoTest PRIVATE ${DEFS} JucePlugin_Name="MORSO")
  target_link_libraries(MorsoTest PRIVATE ${MORSO_FRAMEWORKS} MorsoData juce::juce_audio_utils juce::juce_audio_formats juce::juce_opengl juce::juce_recommended_config_flags)
endif()
