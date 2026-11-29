# ours-blanc Studio for ours-blanc OS (Linux; the same code builds on macOS / Windows)
#   cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release [-DJUCE_DIR=/path/to/JUCE-8.0.4] && cmake --build build
cmake_minimum_required(VERSION 3.22)
project(OURS_BLANC_STUDIO VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)

if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_gui_app(OursBlancStudio
    PRODUCT_NAME "ours-blanc-studio"
    VERSION 0.1.0
    COMPANY_NAME "ours-blanc")

set(OB37 ${CMAKE_CURRENT_SOURCE_DIR}/third_party/ob37)
target_sources(OursBlancStudio PRIVATE
    Source/Main.cpp
    Source/Engine.cpp
    Source/UI.cpp
    Source/Pb100.cpp
    Source/Fm4.cpp
    Source/FxProcessor.cpp
    ${OB37}/apple/app/Processor.cpp
    ${OB37}/apple/app/Editor.cpp
    ${OB37}/apple/app/PresetLibrary.cpp
    ${OB37}/apple/app/KeyboardLink.cpp
    ${OB37}/apple/engine/ob_engine.c)
set_source_files_properties(${OB37}/apple/engine/ob_engine.c PROPERTIES LANGUAGE C COMPILE_OPTIONS "-w")
set_source_files_properties(Source/FxProcessor.cpp PROPERTIES COMPILE_OPTIONS "-w")
target_include_directories(OursBlancStudio PRIVATE
    Source ${OB37}/apple/app ${OB37}/apple/engine ${OB37}/firmware/src ${OB37}/firmware/hal ${OB37}/firmware/gen
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/fxcore)

target_compile_definitions(OursBlancStudio PRIVATE
    OBS_VERSION="${PROJECT_VERSION}"
    APP_VER="2.1"
    OB_ICLOUD_CONTAINER=""
    JUCE_APPLICATION_NAME_STRING="ours-blanc Studio"
    JUCE_APPLICATION_VERSION_STRING="${PROJECT_VERSION}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_PLUGINHOST_VST3=1
    JUCE_PLUGINHOST_LV2=1
    JUCE_JACK=1
    JUCE_ALSA=1
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_USE_FLAC=1
    JUCE_USE_OGGVORBIS=1)

target_link_libraries(OursBlancStudio
    PRIVATE juce::juce_audio_utils juce::juce_audio_formats juce::juce_audio_processors juce::juce_gui_extra
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

install(TARGETS OursBlancStudio RUNTIME DESTINATION bin)
