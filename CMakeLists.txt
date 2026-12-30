cmake_minimum_required(VERSION 3.22)

project(MicModelEngine VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")

# Versão do JUCE fixada para reprodutibilidade
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(MicModelEngine
    COMPANY_NAME            "MicModel"
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Mmdl
    PLUGIN_CODE             Mmd1
    FORMATS                 VST3
    PRODUCT_NAME            "MicModel Engine B3"
    VST3_CATEGORIES         "Fx" "Tools"
)

juce_generate_juce_header(MicModelEngine)

target_sources(MicModelEngine PRIVATE
    src/core/PluginProcessor.cpp
    src/core/PluginEditor.cpp
    src/database/MicrophoneDatabase.cpp
    src/dsp/DSPUtilities.cpp
    src/dsp/SpectralModeling.cpp
    src/dsp/ProximityProcessor.cpp
    src/dsp/PresenceProcessor.cpp
    src/dsp/HarmonicProcessor.cpp
    src/dsp/PolarPatternProcessor.cpp
    src/presets/PresetManager.cpp
)

target_compile_definitions(MicModelEngine PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
)

target_link_libraries(MicModelEngine PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_basics
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

# ---------------------------------------------------------------------------
# Testes automatizados (executável independente, sem a UI)
# ---------------------------------------------------------------------------
juce_add_console_app(MicModelEngineTests PRODUCT_NAME "MicModel Engine Tests")

target_sources(MicModelEngineTests PRIVATE
    tests/TestMain.cpp
    tests/DSPTests.cpp
    tests/DatabaseTests.cpp
    tests/PresetTests.cpp
    src/core/PluginProcessor.cpp
    src/core/PluginEditor.cpp
    src/database/MicrophoneDatabase.cpp
    src/dsp/DSPUtilities.cpp
    src/dsp/SpectralModeling.cpp
    src/dsp/ProximityProcessor.cpp
    src/dsp/PresenceProcessor.cpp
    src/dsp/HarmonicProcessor.cpp
    src/dsp/PolarPatternProcessor.cpp
    src/presets/PresetManager.cpp
)

target_include_directories(MicModelEngineTests PRIVATE src)

target_compile_definitions(MicModelEngineTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_UNIT_TESTS=1
)

target_link_libraries(MicModelEngineTests PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_core
    juce::juce_dsp
    juce::juce_gui_basics
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

# Codificação UTF-8 para evitar acentos quebrados
target_compile_options(MicModelEngine PRIVATE /utf-8)
target_compile_options(MicModelEngineTests PRIVATE /utf-8)
