# WUESTENWIND - the plugin (VST3; AU on the Mac, LV2 on Linux) and the standalone app, with JUCE 8.
#   cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release
# JUCE comes from GitHub (or -DWW_JUCE_DIR=/path/to/JUCE).
cmake_minimum_required(VERSION 3.22)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    endif()
endif()
# Windows: build the MSVC runtime into the plugin (no MSVCP140.dll needed). Must be set before project().
if(WIN32)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

file(STRINGS VERSION WW_VERSION LIMIT_COUNT 1)
string(STRIP "${WW_VERSION}" WW_VERSION)
project(Wuestenwind VERSION ${WW_VERSION} LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(WW_JUCE_DIR "" CACHE PATH "a JUCE checkout (empty: from GitHub)")
set(WW_FORMATS "" CACHE STRING "the formats (empty: VST3 and Standalone; AU on the Mac, LV2 on Linux)")
option(WW_TOOLS "the panel's picture and the tests (tools/)" OFF)
if(WW_JUCE_DIR)
    add_subdirectory(${WW_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.15
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

if(WW_FORMATS)
    set(FORMATS ${WW_FORMATS})
else()
    set(FORMATS VST3 Standalone)
    if(APPLE)
        list(APPEND FORMATS AU)
    elseif(UNIX)
        list(APPEND FORMATS LV2)
    endif()
endif()

juce_add_plugin(Wuestenwind
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/res/icon.png"
    PRODUCT_NAME "WUESTENWIND"
    COMPANY_NAME "swtdr34mz"
    BUNDLE_ID "com.swtdr34mz.wuestenwind"
    PLUGIN_MANUFACTURER_CODE Swtd
    PLUGIN_CODE Wstw
    FORMATS ${FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    LV2URI "https://github.com/swtdr34mz-afk/WUESTENWIND"
    MICROPHONE_PERMISSION_ENABLED FALSE
    BLUETOOTH_PERMISSION_ENABLED TRUE
    BLUETOOTH_PERMISSION_TEXT "WUESTENWIND uses Bluetooth to connect Bluetooth MIDI keyboards and controllers.")

file(GLOB WW_DATA CONFIGURE_DEPENDS res/gui/*.jpg res/gui/*.png res/gui/*.ttf)
list(APPEND WW_DATA res/swtdr34mz-tag.png res/tones.raw)      # the recorded tones: tools/recorded/bake.py
juce_add_binary_data(WWData SOURCES ${WW_DATA})
set(WW_SOURCES src/PluginProcessor.cpp src/PluginEditor.cpp)
set(WW_INCLUDES src common dsp)

target_sources(Wuestenwind PRIVATE ${WW_SOURCES})
if(MSVC)
    target_compile_options(Wuestenwind PRIVATE /fp:fast /O2 /bigobj)
else()
    target_compile_options(Wuestenwind PRIVATE -O3 -ffast-math -fno-finite-math-only)
endif()
target_include_directories(Wuestenwind PRIVATE ${WW_INCLUDES})
target_compile_definitions(Wuestenwind PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)
target_link_libraries(Wuestenwind
    PRIVATE
        WWData
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        $<$<NOT:$<PLATFORM_ID:Linux>>:juce::juce_recommended_lto_flags>      # (GCC 11's link-time optimiser crashes on this plugin)
        juce::juce_recommended_warning_flags)

# the panel as a picture and the plugin's tests, without a DAW
if(WW_TOOLS)
    set(WW_TOOL_DEFS
        JucePlugin_Name="WUESTENWIND" JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=0
        JucePlugin_IsMidiEffect=0 JucePlugin_EditorRequiresKeyboardFocus=0
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_ALSA=0 JUCE_JACK=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0
        JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XSHM=0 JUCE_USE_XRENDER=0 JUCE_USE_XCURSOR=0
        JUCE_MODAL_LOOPS_PERMITTED=1)
    juce_add_binary_data(WWToolData SOURCES ${WW_DATA})
    foreach(t ww_test)
        juce_add_console_app(${t} PRODUCT_NAME "${t}")
        target_sources(${t} PRIVATE tools/${t}.cpp ${WW_SOURCES})
        target_include_directories(${t} PRIVATE ${WW_INCLUDES})
        target_compile_definitions(${t} PRIVATE ${WW_TOOL_DEFS})
        target_link_libraries(${t} PRIVATE WWToolData juce::juce_audio_utils juce::juce_recommended_config_flags)
    endforeach()
endif()

# the plugin standard's checks, the same for all plugins (common/tools): -DSWTD_STANDARD=ON, target StandardTest
include(common/tools/standard.cmake)
