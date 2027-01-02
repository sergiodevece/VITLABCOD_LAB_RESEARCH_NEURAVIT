cmake_minimum_required(VERSION 3.22)
project(NeuravitPolar VERSION 0.1.7 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    add_compile_options(/utf-8 /bigobj)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

enable_testing()
add_executable(PolarTests tests/Core.cpp)
target_include_directories(PolarTests PRIVATE Source)
add_test(NAME PolarCore COMMAND PolarTests)
option(NV_ONLY_DSP "Compile only portable tests" OFF)
if(NV_ONLY_DSP)
    return()
endif()

include(FetchContent)
if(MINGW)
    # Last JUCE generation to support MinGW. Do not mix with JUCE 8 on this target.
    FetchContent_Declare(JUCE URL https://codeload.github.com/juce-framework/JUCE/tar.gz/refs/tags/7.0.12
        URL_HASH SHA256=94e3b35e1990cd67f59736bb5e1eff1cfd9590b16fea82696f309a8f59452434)
    add_link_options(-static -static-libgcc -static-libstdc++ -s)
    target_link_options(PolarTests PRIVATE -static)
    add_compile_options(-Wa,-mbig-obj)
else()
    FetchContent_Declare(JUCE URL https://codeload.github.com/juce-framework/JUCE/tar.gz/refs/tags/8.0.12
        URL_HASH SHA256=dec1a8baee5aaec4502b717a421b850e257ab7e9c2efd03766185ec1957cf102)
endif()
FetchContent_MakeAvailable(JUCE)
set(formats VST3)
if(APPLE)
    list(APPEND formats AU)
endif()
set(manifest TRUE)
if(CMAKE_CROSSCOMPILING OR MINGW)
    set(manifest FALSE)
endif()
juce_add_plugin(Neuravit
    PRODUCT_NAME "NEURAVIT"
    COMPANY_NAME "VITLABCOD"
    BUNDLE_ID org.serxdev.vitlabcod.neuravit
    PLUGIN_MANUFACTURER_CODE Vtlc
    PLUGIN_CODE NrvP
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    VST3_CATEGORIES Instrument Synth
    VST3_AUTO_MANIFEST ${manifest}
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS ${formats})
target_sources(Neuravit PRIVATE Source/Editor.cpp Source/Processor.cpp)
target_compile_definitions(Neuravit PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_REPORT_APP_USAGE=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Neuravit PRIVATE juce::juce_audio_processors)
