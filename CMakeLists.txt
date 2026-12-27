cmake_minimum_required(VERSION 3.22)

# With Ninja, CMake takes the first compiler on PATH, which on Windows is often a MinGW
# gcc that JUCE does not support. Asking for cl makes a missing Visual Studio environment
# fail immediately. This, and the macOS version below, have to come before project().
if(CMAKE_HOST_WIN32
        AND NOT DEFINED CMAKE_CXX_COMPILER AND NOT DEFINED ENV{CXX}
        AND NOT DEFINED CMAKE_C_COMPILER AND NOT DEFINED ENV{CC})
    set(CMAKE_C_COMPILER cl)
    set(CMAKE_CXX_COMPILER cl)
endif()

set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "Minimum macOS version")

project(TuneNest VERSION 0.1.0 LANGUAGES C CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "TuneNest is 64-bit only. Use an x64 toolchain.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Puts Visual C++'s runtime inside the plugin, so that it loads without the redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

enable_testing()

# JUCE 8 is used under its AGPLv3 option. Tag 8.0.18-security is commit
# e929d107f59a7d14d826236bbe66fcc4ee46fdc8. The hash makes the build fail if the tag moves.
include(FetchContent)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

FetchContent_Declare(JUCE
    URL      https://github.com/juce-framework/JUCE/archive/refs/tags/8.0.18-security.tar.gz
    URL_HASH SHA256=2e62c172517b7e22b1b1f20650a853223da418e197c4bfe27ade56e849abc3e2)
FetchContent_MakeAvailable(JUCE)

# Hosts identify the plugin by the two codes, so changing either one breaks saved projects.
juce_add_plugin(TuneNest
    COMPANY_NAME "TuneNest"
    PRODUCT_NAME "TuneNest"
    BUNDLE_ID "com.tunenest.plugin"
    DESCRIPTION "Monophonic chromatic tuner"
    PLUGIN_MANUFACTURER_CODE Tune
    PLUGIN_CODE Tnst
    FORMATS VST3
    VST3_CATEGORIES Fx Analyzer
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

set(TUNENEST_SOURCES
    src/CentsGauge.cpp
    src/LevelMeter.cpp
    src/NoteDisplay.cpp
    src/Note.cpp
    src/PitchDetector.cpp
    src/PitchTracker.cpp
    src/PluginEditor.cpp
    src/PluginProcessor.cpp
    src/TunerLookAndFeel.cpp)

target_sources(TuneNest PRIVATE ${TUNENEST_SOURCES})

target_compile_definitions(TuneNest PUBLIC
    JUCE_VST3_CAN_REPLACE_VST2=0
    # Neither is used, and each would add a system dependency.
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0)

target_link_libraries(TuneNest
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags)

# The tests link the plugin's own code, so JUCE is not compiled a second time for them.
set(TUNENEST_TEST_SOURCES
    tests/Main.cpp
    tests/PitchTests.cpp
    tests/ProcessorTests.cpp)

add_executable(TuneNestTests ${TUNENEST_TEST_SOURCES})
target_include_directories(TuneNestTests PRIVATE src $<TARGET_PROPERTY:TuneNest,INCLUDE_DIRECTORIES>)
target_link_libraries(TuneNestTests PRIVATE TuneNest)

# One test per suite, so that ctest can run them side by side.
foreach(suite Accuracy Tracking Processor)
    add_test(NAME ${suite} COMMAND TuneNestTests ${suite})
endforeach()

# Strict warnings go on our files only. JUCE's modules compile inside the plugin target, so
# target-wide flags would apply to them too.
# CI turns the option on. It is off otherwise, so that the new warnings of a newer compiler do
# not stop anyone from building.
option(TUNENEST_WARNINGS_AS_ERRORS "Fail the build on a warning in TuneNest's own code" OFF)

if(MSVC)
    set(TUNENEST_WARNING_FLAGS /W4 $<$<BOOL:${TUNENEST_WARNINGS_AS_ERRORS}>:/WX>)
else()
    set(TUNENEST_WARNING_FLAGS -Wall -Wextra $<$<BOOL:${TUNENEST_WARNINGS_AS_ERRORS}>:-Werror>)
endif()

set_source_files_properties(${TUNENEST_SOURCES} ${TUNENEST_TEST_SOURCES} PROPERTIES
    COMPILE_OPTIONS "${TUNENEST_WARNING_FLAGS}")

# What a release contains. The licences ask for their texts to go along with the plugin.
get_target_property(TUNENEST_BUNDLE TuneNest_VST3 JUCE_PLUGIN_ARTEFACT_FILE)
install(DIRECTORY "${TUNENEST_BUNDLE}" DESTINATION . USE_SOURCE_PERMISSIONS COMPONENT TuneNest)
install(FILES LICENSE DESTINATION . RENAME LICENSE.txt COMPONENT TuneNest)
install(FILES THIRD-PARTY-NOTICES.txt DESTINATION . COMPONENT TuneNest)

# The package target makes a ZIP in dist/. Only the component above goes in, as JUCE has
# things of its own to install.
if(WIN32)
    set(TUNENEST_PLATFORM Windows)
elseif(APPLE)
    set(TUNENEST_PLATFORM macOS)
else()
    set(TUNENEST_PLATFORM ${CMAKE_SYSTEM_NAME})
endif()

set(CPACK_GENERATOR ZIP)
set(CPACK_INSTALL_CMAKE_PROJECTS "${CMAKE_BINARY_DIR};TuneNest;TuneNest;/")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}")
set(CPACK_OUTPUT_FILE_PREFIX "${CMAKE_SOURCE_DIR}/dist")
set(CPACK_PACKAGE_FILE_NAME "TuneNest-VST3-${TUNENEST_PLATFORM}-${PROJECT_VERSION}")
include(CPack)
