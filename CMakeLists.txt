cmake_minimum_required(VERSION 3.15)
project(MemoryLane VERSION 1.0.0)

# [핵심 수정] C++ 표준을 17로 강제 설정 (JUCE는 C++17 이상 권장)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE 프레임워크 다운로드
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        master
)
FetchContent_MakeAvailable(JUCE)

# 플러그인 설정
juce_add_plugin(MemoryLane
    COMPANY_NAME "Rosid"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE "Rsid"
    PLUGIN_CODE "Mmln"
    FORMATS VST3 AU
    PRODUCT_NAME "Memory Lane"
)

# 소스 파일 연결
target_sources(MemoryLane PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)

# 라이브러리 연결
target_link_libraries(MemoryLane PRIVATE
    juce::juce_audio_utils
    juce::juce_gui_basics
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
