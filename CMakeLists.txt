cmake_minimum_required(VERSION 3.22)

project(ModBank VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

add_library(modbank_engine STATIC
    Source/Dsp/Engine.cpp
    Source/Dsp/Presets.cpp)
target_include_directories(modbank_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Source)
target_compile_features(modbank_engine PUBLIC cxx_std_17)
if(MSVC)
    target_compile_options(modbank_engine PRIVATE /W4 /utf-8)
else()
    target_compile_options(modbank_engine PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

enable_testing()
add_executable(ModBankTests Tests/TestMain.cpp)
target_link_libraries(ModBankTests PRIVATE modbank_engine)
add_test(NAME engine COMMAND ModBankTests)

option(MODBANK_BUILD_PLUGIN "Build the JUCE plugin, standalone, and screenshot tool" ON)

if(MODBANK_BUILD_PLUGIN)
    set(JUCE_BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
    set(JUCE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(JUCE_WEB_BROWSER OFF CACHE BOOL "" FORCE)
    set(JUCE_USE_CURL OFF CACHE BOOL "" FORCE)
    set(JUCE_JACK OFF CACHE BOOL "" FORCE)

    if(MODBANK_JUCE_PATH)
        add_subdirectory(${MODBANK_JUCE_PATH} ${CMAKE_BINARY_DIR}/juce EXCLUDE_FROM_ALL)
    else()
        include(FetchContent)
        FetchContent_Declare(JUCE
            GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
            GIT_TAG 9.0.6
            GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(JUCE)
    endif()

    if(APPLE)
        set(MODBANK_FORMATS VST3 AU Standalone)
    else()
        set(MODBANK_FORMATS VST3 Standalone)
    endif()

    juce_add_plugin(ModBank
        COMPANY_NAME "Relyea"
        BUNDLE_ID com.relyea.modbank
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
        PLUGIN_MANUFACTURER_CODE Rlya
        PLUGIN_CODE Mbnk
        FORMATS ${MODBANK_FORMATS}
        PRODUCT_NAME "ModBank"
        PLUGIN_NAME "ModBank"
        VST3_CATEGORIES Fx Filter Distortion
        AU_MAIN_TYPE kAudioUnitType_Effect
        NEEDS_WEB_BROWSER FALSE)

    set(MODBANK_UI_SOURCES
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/WindowPlacement.cpp)
    if(APPLE)
        enable_language(OBJCXX)
        list(APPEND MODBANK_UI_SOURCES Source/WindowPlacement_mac.mm)
    elseif(WIN32)
        list(APPEND MODBANK_UI_SOURCES Source/WindowPlacement_windows.cpp)
    else()
        list(APPEND MODBANK_UI_SOURCES Source/WindowPlacement_linux.cpp)
    endif()

    target_sources(ModBank PRIVATE ${MODBANK_UI_SOURCES})

    target_compile_definitions(ModBank PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0)

    target_link_libraries(ModBank
        PRIVATE
            modbank_engine
            juce::juce_audio_utils
            juce::juce_gui_extra
            juce::juce_recommended_config_flags)

    add_executable(ModBankRender Source/RenderMain.cpp)
    target_link_libraries(ModBankRender PRIVATE modbank_engine)

    add_executable(ModBankShot
        Source/ShotMain.cpp
        ${MODBANK_UI_SOURCES})
    target_compile_definitions(ModBankShot PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0)
    target_link_libraries(ModBankShot PRIVATE
        modbank_engine
        juce::juce_audio_utils
        juce::juce_gui_extra
        juce::juce_recommended_config_flags)

    if(APPLE)
        set_target_properties(ModBank ModBankShot PROPERTIES
            XCODE_ATTRIBUTE_CLANG_LINK_OBJC_RUNTIME YES)
    endif()
endif()
