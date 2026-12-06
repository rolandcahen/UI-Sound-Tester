cmake_minimum_required(VERSION 3.22)

project(Binauraliser VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

add_subdirectory(JUCE)

#-------------------------------------------------------------------------------
# libmysofa (lecture des fichiers SOFA), compilée directement en bibliothèque statique
find_package(ZLIB REQUIRED)

set(MYSOFA_DIR ${CMAKE_CURRENT_SOURCE_DIR}/libmysofa/src)
set(MYSOFA_GEN ${CMAKE_CURRENT_BINARY_DIR}/mysofa_gen)
file(WRITE ${MYSOFA_GEN}/config.h
     "#pragma once\n#define CMAKE_INSTALL_PREFIX \"/usr/local\"\n#define CPACK_PACKAGE_VERSION_MAJOR 1\n#define CPACK_PACKAGE_VERSION_MINOR 3\n#define CPACK_PACKAGE_VERSION_PATCH 5\n")
file(WRITE ${MYSOFA_GEN}/mysofa_export.h "#pragma once\n#define MYSOFA_EXPORT\n")

add_library(mysofa_static STATIC
    ${MYSOFA_DIR}/hrtf/reader.c
    ${MYSOFA_DIR}/hdf/superblock.c
    ${MYSOFA_DIR}/hdf/dataobject.c
    ${MYSOFA_DIR}/hdf/btree.c
    ${MYSOFA_DIR}/hdf/fractalhead.c
    ${MYSOFA_DIR}/hdf/gunzip.c
    ${MYSOFA_DIR}/hdf/gcol.c
    ${MYSOFA_DIR}/hrtf/check.c
    ${MYSOFA_DIR}/hrtf/spherical.c
    ${MYSOFA_DIR}/hrtf/lookup.c
    ${MYSOFA_DIR}/hrtf/tools.c
    ${MYSOFA_DIR}/hrtf/kdtree.c
    ${MYSOFA_DIR}/hrtf/neighbors.c
    ${MYSOFA_DIR}/hrtf/interpolate.c
    ${MYSOFA_DIR}/hrtf/resample.c
    ${MYSOFA_DIR}/hrtf/loudness.c
    ${MYSOFA_DIR}/hrtf/minphase.c
    ${MYSOFA_DIR}/hrtf/easy.c
    ${MYSOFA_DIR}/hrtf/cache.c
    ${MYSOFA_DIR}/resampler/speex_resampler.c)
set_target_properties(mysofa_static PROPERTIES C_STANDARD 99)
target_include_directories(mysofa_static PUBLIC ${MYSOFA_DIR}/hrtf ${MYSOFA_GEN})
target_link_libraries(mysofa_static PUBLIC ZLIB::ZLIB)
if(NOT MSVC)
    target_compile_options(mysofa_static PRIVATE -w)
    if(NOT APPLE)
        target_link_libraries(mysofa_static PUBLIC m)
    endif()
endif()

#-------------------------------------------------------------------------------
# HRTF par défaut : Neumann KU100, TH Köln (CC BY-SA 3.0), grille ~4°
juce_add_binary_data(BinauraliserData SOURCES Resources/KU100_THK_4deg.hrir)

juce_add_plugin(Binauraliser
    COMPANY_NAME                "RolandCahen"
    COMPANY_CODE                "RCah"
    PLUGIN_MANUFACTURER_CODE    "RCah"
    PLUGIN_CODE                 "Bnrl"
    BUNDLE_ID                   "fr.rolandcahen.binauraliser"
    PRODUCT_NAME                "Binauraliser"
    DESCRIPTION                 "Binauralisation multicanal temps reel (HRTF SOFA, KU100 par defaut)"
    FORMATS                     VST3 AU
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES             Fx Spatial Surround
    AU_MAIN_TYPE                kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD     TRUE)

set(BINAURALISER_SOURCES
    Source/Hrtf.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_sources(Binauraliser PRIVATE ${BINAURALISER_SOURCES})

target_compile_definitions(Binauraliser PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Binauraliser
    PRIVATE
        BinauraliserData
        mysofa_static
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

#-------------------------------------------------------------------------------
# Outils en ligne de commande (hors build par défaut)
#   cmake --build build --target BinauralTest   && ./build/BinauralTest_artefacts/Release/BinauralTest
#   cmake --build build --target BinauralRender && ./build/BinauralRender_artefacts/Release/BinauralRender in.wav out.wav
foreach(tool BinauralTest BinauralRender)
    juce_add_console_app(${tool} PRODUCT_NAME "${tool}")
    target_compile_definitions(${tool} PRIVATE JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0 JucePlugin_Name="Binauraliser")
    set_target_properties(${tool} PROPERTIES EXCLUDE_FROM_ALL TRUE)
    target_link_libraries(${tool} PRIVATE BinauraliserData mysofa_static juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endforeach()
target_sources(BinauralTest   PRIVATE Tests/BinauralTest.cpp ${BINAURALISER_SOURCES})
target_sources(BinauralRender PRIVATE Tools/BinauralRender.cpp ${BINAURALISER_SOURCES})
