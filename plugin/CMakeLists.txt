cmake_minimum_required(VERSION 3.22)
project(FysiskPiano VERSION 0.2.1)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)   # the string design is slow in Debug
endif()

# --- JUCE: use -DJUCE_PATH=/path/to/JUCE, or an installed JUCE, or fetch it ---
set(JUCE_PATH "" CACHE PATH "Path to a JUCE checkout (folder that contains modules/)")
if(JUCE_PATH)
    add_subdirectory(${JUCE_PATH} JUCE EXCLUDE_FROM_ALL)
else()
    find_package(JUCE CONFIG QUIET)
    if(NOT JUCE_FOUND)
        include(FetchContent)
        FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                                  GIT_TAG 9.0.5 GIT_SHALLOW ON)
        FetchContent_MakeAvailable(JUCE)
    endif()
endif()

option(FYSISKPIANO_COPY_AFTER_BUILD "Install plugins to the user plugin folders after build" ON)

# --- the piano engine (plain C++17, no JUCE): Core/engine in the package, ../engine in the git repo ---
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/Core/engine/piano.cpp)
    set(PIANO_ENGINE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/Core/engine)
else()
    set(PIANO_ENGINE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../engine)
endif()
add_library(piano_engine STATIC ${PIANO_ENGINE_DIR}/piano.cpp)
target_include_directories(piano_engine PUBLIC ${PIANO_ENGINE_DIR})
target_compile_definitions(piano_engine PUBLIC PIANO_NO_ENV)
set_target_properties(piano_engine PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(NOT MSVC)
    target_compile_options(piano_engine PRIVATE -O3)
endif()

# AU type aumu (instrument): MIDI in, stereo out.
# Never change PLUGIN_CODE / type after release: saved sessions find the plugin by type + subtype + manufacturer.
juce_add_plugin(FysiskPiano
    COMPANY_NAME "ARTINOD"
    PLUGIN_MANUFACTURER_CODE Artn
    PLUGIN_CODE FyPn
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD ${FYSISKPIANO_COPY_AFTER_BUILD}
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "FYSISK PIANO"
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Piano
    BUNDLE_ID no.artinod.fysiskpiano)

target_sources(FysiskPiano PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(FysiskPiano PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(FysiskPiano
    PRIVATE
        piano_engine
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# --- optional offline test (no audio device, no display needed) ---
option(FYSISKPIANO_BUILD_TESTS "Build the offline plugin test" OFF)
if(FYSISKPIANO_BUILD_TESTS)
    juce_add_console_app(FysiskPianoOfflineTest PRODUCT_NAME "FysiskPianoOfflineTest")
    target_sources(FysiskPianoOfflineTest PRIVATE
        Tests/OfflineTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(FysiskPianoOfflineTest PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1 JUCE_MODAL_LOOPS_PERMITTED=1
        JucePlugin_Name="FYSISK PIANO")
    target_link_libraries(FysiskPianoOfflineTest PRIVATE piano_engine juce::juce_audio_utils juce::juce_audio_formats
        PUBLIC juce::juce_recommended_config_flags)
endif()
