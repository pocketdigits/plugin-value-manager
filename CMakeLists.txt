cmake_minimum_required(VERSION 3.22)

project(PluginValueManager VERSION 1.3.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE wird beim ersten Konfigurieren automatisch heruntergeladen (kein Git noetig).
include(FetchContent)
FetchContent_Declare(juce
    URL https://github.com/juce-framework/JUCE/archive/refs/tags/8.0.4.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(juce)

juce_add_plugin(PluginValueManager
    COMPANY_NAME                "pocketdigits"
    PRODUCT_NAME                "Plugin Value Manager"
    PLUGIN_MANUFACTURER_CODE    Pvma
    PLUGIN_CODE                 Pvm1
    FORMATS                     VST3 Standalone
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Analyzer)

juce_add_binary_data(PVMBinaryData SOURCES Resources/prices.json)

target_sources(PluginValueManager PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Core/I18n.cpp
    Source/Core/PriceDatabase.cpp
    Source/Core/UserLedger.cpp
    Source/Core/PluginScanner.cpp
    Source/Core/WinFileInfo.cpp
    Source/Core/ValueEngine.cpp
    Source/Core/CollectionModel.cpp
    Source/Core/UpdateChecker.cpp
    Source/UI/Widgets.cpp
    Source/UI/OverviewPage.cpp
    Source/UI/PluginsPage.cpp
    Source/UI/SettingsPage.cpp)

target_compile_definitions(PluginValueManager PUBLIC
    PVM_VERSION="${PROJECT_VERSION}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:PluginValueManager,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:PluginValueManager,JUCE_VERSION>")

# Quelltexte sind UTF-8 (Umlaute in der Oberflaeche)
target_compile_options(PluginValueManager PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

target_link_libraries(PluginValueManager
    PRIVATE
        PVMBinaryData
        juce::juce_audio_utils
        juce::juce_gui_extra
        $<$<PLATFORM_ID:Windows>:version>
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
