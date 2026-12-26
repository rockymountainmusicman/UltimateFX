cmake_minimum_required(VERSION 3.22)

project(UltimateFX VERSION 0.1.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Windows: the C++ runtime built in, so the plugin loads on any PC
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

enable_testing()

# ---- the engine's tests (no JUCE needed) ----
add_executable(EngineTest tests/EngineTest.cpp)
target_include_directories(EngineTest PRIVATE Source)
add_test(NAME EngineTest COMMAND EngineTest)

# ---- the VST3 plugin ----
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.12 GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(UltimateFX
    COMPANY_NAME "Umberfield Audio"
    PLUGIN_MANUFACTURER_CODE Ufxa
    PLUGIN_CODE Ulfx
    FORMATS VST3 AU
    PRODUCT_NAME "UltimateFX"
    BUNDLE_ID com.ufxaudio.ultimatefx
    VST3_CATEGORIES Fx Reverb Delay
    COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(UltimateFX PRIVATE Source/PluginProcessor.cpp Source/PluginEntry.cpp)
target_include_directories(UltimateFX PRIVATE Source)
target_compile_definitions(UltimateFX PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(UltimateFX PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
