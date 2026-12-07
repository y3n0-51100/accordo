# ==============================================================================
#  ACCORDO — générateur de progressions d'accords (VST3 / AU / Standalone)
#  Build : voir scripts/build_mac.sh (macOS) ou README.md
# ==============================================================================
cmake_minimum_required(VERSION 3.22)

if(APPLE)
    # Binaire universel Apple Silicon + Intel, macOS 11 minimum
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "macOS minimum")
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Architectures")
    endif()
endif()

project(ACCORDO VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

option(ACCORDO_BUILD_TOOLS  "Construit les tests et l'outil de captures" OFF)
option(ACCORDO_COPY_PLUGINS "Copie les plugins dans le dossier système après build" OFF)

# ------------------------------------------------------------------------------
#  JUCE : dossier local ./JUCE sinon téléchargement automatique
# ------------------------------------------------------------------------------
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(juce)
endif()

if(APPLE)
    set(ACCORDO_FORMATS VST3 AU Standalone)
else()
    set(ACCORDO_FORMATS VST3 Standalone)
endif()

juce_add_plugin(Accordo
    COMPANY_NAME                "Accordo"
    COMPANY_WEBSITE             "https://accordo.local"
    BUNDLE_ID                   "com.accordo.chords"
    PLUGIN_MANUFACTURER_CODE    Acrd
    PLUGIN_CODE                 Acd1
    PRODUCT_NAME                "Accordo"
    DESCRIPTION                 "Chord progression generator"
    VERSION                     1.0.0
    FORMATS                     ${ACCORDO_FORMATS}
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           TRUE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    VST3_CATEGORIES             Instrument Generator
    AU_MAIN_TYPE                kAudioUnitType_MusicDevice
    COPY_PLUGIN_AFTER_BUILD     ${ACCORDO_COPY_PLUGINS})

# Polices embarquées (Inter, licence SIL OFL)
juce_add_binary_data(AccordoAssets
    HEADER_NAME AccordoAssets.h
    NAMESPACE   AccordoAssets
    SOURCES
        Resources/Fonts/Inter-Regular.otf
        Resources/Fonts/Inter-Medium.otf
        Resources/Fonts/Inter-SemiBold.otf
        Resources/Fonts/Inter-Bold.otf)

set(ACCORDO_CORE_SOURCES
    Source/Core/Theory.cpp
    Source/Core/Voicing.cpp
    Source/Core/ProgressionLibrary.cpp
    Source/Core/ChordGenerator.cpp
    Source/Core/ChordModel.cpp
    Source/Core/AudioChordDetector.cpp
    Source/Core/MidiFileIO.cpp
    Source/Core/UserLibrary.cpp
    Source/DSP/SynthEngine.cpp)

set(ACCORDO_UI_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/UI/Theme.cpp
    Source/UI/Widgets.cpp
    Source/UI/HeaderBar.cpp
    Source/UI/Toolbar.cpp
    Source/UI/PadGrid.cpp
    Source/UI/NoteEditor.cpp
    Source/UI/KeyboardStrip.cpp
    Source/UI/FooterBar.cpp
    Source/UI/BrowserPanel.cpp
    Source/UI/FormulaPanel.cpp
    Source/UI/MyChordsPanel.cpp
    Source/UI/AudioPanel.cpp)

set(ACCORDO_COMMON_DEFS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_USE_FLAC=1
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_sources(Accordo PRIVATE ${ACCORDO_CORE_SOURCES} ${ACCORDO_UI_SOURCES})
target_include_directories(Accordo PRIVATE Source)
target_compile_definitions(Accordo PUBLIC ${ACCORDO_COMMON_DEFS} JUCE_MODAL_LOOPS_PERMITTED=0)
target_link_libraries(Accordo
    PRIVATE
        AccordoAssets
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ------------------------------------------------------------------------------
#  Outils (Linux/macOS) : tests unitaires + génération des captures d'écran
# ------------------------------------------------------------------------------
if(ACCORDO_BUILD_TOOLS)
    juce_add_console_app(AccordoTests PRODUCT_NAME "AccordoTests")
    target_sources(AccordoTests PRIVATE Tools/Tests.cpp ${ACCORDO_CORE_SOURCES})
    target_include_directories(AccordoTests PRIVATE Source)
    target_compile_definitions(AccordoTests PRIVATE ${ACCORDO_COMMON_DEFS})
    target_link_libraries(AccordoTests PRIVATE
        juce::juce_audio_utils juce::juce_audio_formats juce::juce_dsp
        juce::juce_recommended_config_flags)

    juce_add_console_app(AccordoShots PRODUCT_NAME "AccordoShots")
    target_sources(AccordoShots PRIVATE Tools/Screenshots.cpp ${ACCORDO_CORE_SOURCES} ${ACCORDO_UI_SOURCES})
    target_include_directories(AccordoShots PRIVATE Source)
    target_compile_definitions(AccordoShots PRIVATE ${ACCORDO_COMMON_DEFS} ACCORDO_TOOL_BUILD=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(AccordoShots PRIVATE
        AccordoAssets
        juce::juce_audio_utils juce::juce_audio_formats juce::juce_dsp
        juce::juce_recommended_config_flags)
endif()

# Hôte de test : charge le VST3 compilé et vérifie MIDI, audio et sauvegarde d'état
if(ACCORDO_BUILD_TOOLS)
    juce_add_console_app(AccordoHostTest PRODUCT_NAME "AccordoHostTest")
    target_sources(AccordoHostTest PRIVATE Tools/HostTest.cpp)
    target_compile_definitions(AccordoHostTest PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(AccordoHostTest PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_recommended_config_flags)
endif()
