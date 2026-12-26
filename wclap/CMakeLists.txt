# SeqVerse as a WCLAP, see circuit-forge/cmake/circuit-forge.cmake for the two configurations. It needs no submodules.
cmake_minimum_required(VERSION 3.25)
project(seqverse-wclap VERSION 1.1.0 LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CIRCUIT_FORGE "${CMAKE_CURRENT_LIST_DIR}/../../circuit-forge" CACHE PATH "circuit-forge checkout")

set(CIRCUIT_FORGE_JUCE_DEFINITIONS
    JucePlugin_Name="SeqVerse" JucePlugin_Desc="SeqVerse" JucePlugin_Manufacturer="Henrik"
    JucePlugin_VersionString="${PROJECT_VERSION}" JucePlugin_IsSynth=0 JucePlugin_WantsMidiInput=1
    JucePlugin_ProducesMidiOutput=1 JucePlugin_IsMidiEffect=0 JucePlugin_EditorRequiresKeyboardFocus=0)
include("${CIRCUIT_FORGE}/cmake/circuit-forge-juce.cmake")

set(ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
set(SRC "${ROOT}/src")
set(BUNDLE "${CMAKE_BINARY_DIR}/seqverse.wclap")

if(CIRCUIT_FORGE_VARIANT STREQUAL "editor")
    circuit_forge_binary_data(FONTS BinaryData "${ROOT}/resources/fonts/ChakraPetch/ChakraPetch-SemiBold.ttf"
        "${ROOT}/resources/fonts/ChakraPetch/ChakraPetch-Bold.ttf" "${ROOT}/resources/fonts/JetBrainsMono/JetBrainsMono-Medium.ttf")
endif()

# With the editor its source includes PluginEditor.h, which needs the fonts' header
add_library(seqverse_processor OBJECT "${SRC}/PluginProcessor.cpp" ${FONTS})
target_include_directories(seqverse_processor PUBLIC "${CMAKE_CURRENT_LIST_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/generated" "${SRC}")
target_compile_definitions(seqverse_processor PUBLIC SEQVERSE_VERSION="${PROJECT_VERSION}" SEQVERSE_WEBCLAP=1
    $<$<NOT:$<STREQUAL:${CIRCUIT_FORGE_VARIANT},editor>>:SEQVERSE_HEADLESS=1>)
target_compile_options(seqverse_processor PRIVATE -w)
target_link_libraries(seqverse_processor PUBLIC circuit_forge_juce)

if(CIRCUIT_FORGE_VARIANT STREQUAL "editor")
    add_executable(seqverse_editor editor.cpp "${SRC}/PluginEditor.cpp")
    target_compile_options(seqverse_editor PRIVATE -w)
    target_link_libraries(seqverse_editor PRIVATE seqverse_processor)
    circuit_forge_editor(seqverse_editor BUNDLE "${BUNDLE}" PAGE "${CMAKE_CURRENT_LIST_DIR}/index.html")
else()
    add_executable(seqverse_module module.cpp "${CIRCUIT_FORGE}/modules/wclap_juce/plugin.cpp")
    target_link_libraries(seqverse_module PRIVATE seqverse_processor)
    circuit_forge_module(seqverse_module BUNDLE "${BUNDLE}")
    add_custom_command(TARGET seqverse_module POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy "${ROOT}/LICENSE" "${BUNDLE}/LICENSE" VERBATIM)
endif()
