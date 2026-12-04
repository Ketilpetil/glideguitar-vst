cmake_minimum_required(VERSION 3.22)

project(GlideGuitarVST VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# No WebKit/CURL — keeps the binary light and host-sandbox friendly.
add_compile_definitions(JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0)

# --- JUCE: use a local checkout (../JUCE) if present, otherwise FetchContent ---
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE/CMakeLists.txt")
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../JUCE" "${CMAKE_BINARY_DIR}/JUCE")
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.15
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# ============================================================================
# GlideGuitarVST — MBV/Kevin Shields-inspirert glide-gitar-effekt (samme
# tr::GlideGuitar-kjerne som i Transformator-DAW-en): Fuzz, BigMuff, Glide
# (pitch + portamento + dubbeltstemmer), reverse reverb, tremolo/shimmer,
# vibrato og stereo-width. Alle parametre er host-automaterbare.
# ============================================================================
set(PLUGIN_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND PLUGIN_FORMATS AU)
else()
    list(APPEND PLUGIN_FORMATS LV2)
endif()

juce_add_plugin(GlideGuitarVST
    PRODUCT_NAME "GlideGuitar"
    BUNDLE_ID    "com.ketile.glideguitar"
    PLUGIN_CODE  "GldG"
    VERSION      0.1.0
    COMPANY_NAME "Ketile"
    PLUGIN_MANUFACTURER_CODE "Ktle"
    FORMATS      ${PLUGIN_FORMATS}
    LV2URI       "https://ketilepetil.github.io/glideguitar-vst"
    IS_SYNTH     FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

target_sources(GlideGuitarVST PRIVATE
    Source/plugin/GlideGuitarProcessor.cpp
    Source/plugin/GlideGuitarEditor.cpp
    Source/core/GlideGuitar.cpp
    Source/core/Effects.cpp
)

target_compile_definitions(GlideGuitarVST PRIVATE
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)

target_link_libraries(GlideGuitarVST PRIVATE
    juce::juce_audio_processors
    juce::juce_audio_devices
    juce::juce_audio_utils
    juce::juce_gui_basics
    juce::juce_gui_extra
    juce::juce_dsp
    juce::juce_recommended_config_flags
)

if(MSVC)
    # MSVC definerer ikke M_PI uten denne
    target_compile_definitions(GlideGuitarVST PRIVATE _USE_MATH_DEFINES)
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(GlideGuitarVST PRIVATE -Wall -Wextra)
endif()
