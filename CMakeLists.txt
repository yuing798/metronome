cmake_minimum_required(VERSION 3.22)

project(Metronome VERSION 0.0.1)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.12  
)
FetchContent_MakeAvailable(JUCE)

if (MSVC)
    # 强制编译器以 UTF-8 编码读取源文件，并以 UTF-8 导出执行文件
    add_compile_options(/utf-8)
endif()

juce_add_plugin(Metronome                       
    COMPANY_NAME "YOK"                          # Specify the name of the plugin's author
    IS_SYNTH TRUE  # Is this a synth or an effect?
    NEEDS_INPUT FALSE                     
    NEEDS_MIDI_INPUT FALSE             # Does the plugin need midi input?
    NEEDS_MIDI_OUTPUT FALSE              # Does the plugin need midi output?
    IS_MIDI_EFFECT FALSE                # Is this plugin a MIDI effect?
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE   
    COPY_PLUGIN_AFTER_BUILD False        
    PLUGIN_MANUFACTURER_CODE Yuse               
    PLUGIN_CODE K0yi                            
                                                
    FORMATS Standalone#Standalone #VST3 AU #如果想要生成AU插件，取消注释AU，并确保在MacOS上构建
                               #如果想要生成VST3插件，取消注释VST3 
    PRODUCT_NAME "Metronome")       

target_sources(Metronome
    PRIVATE
        PluginEditor.cpp
        PluginProcessor.cpp
        mathFunc.cpp
        metronome.cpp
        table.cpp
        UISet.cpp
        dspFilters.cpp
        )

find_path(SIGNALSMITH_STRETCH_INCLUDE_DIRS "signalsmith-stretch/signalsmith-stretch.h")
target_include_directories(Metronome PRIVATE ${SIGNALSMITH_STRETCH_INCLUDE_DIRS})

juce_add_binary_data(AudioData SOURCES
    audio/Agogo.wav
    audio/Castanets.wav
    audio/close_hat.wav
    audio/Drum_Brush_Kit.wav
    audio/kick_drum.wav
    audio/Woodblock.wav
    audio/Xylophone2.wav)

target_compile_definitions(Metronome
    PUBLIC
        # JUCE_WEB_BROWSER and JUCE_USE_CURL would be on by default, but you might not need them.
        JUCE_WEB_BROWSER=0  # If you remove this, add `NEEDS_WEB_BROWSER TRUE` to the `juce_add_plugin` call
        JUCE_USE_CURL=0     # If you remove this, add `NEEDS_CURL TRUE` to the `juce_add_plugin` call
        JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Metronome
    PRIVATE
        AudioData
        # AudioPluginData           # If we'd created a binary data target, we'd link to it here
        
        juce::juce_core
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        # 功能模块
        juce::juce_gui_extra
        juce::juce_audio_utils
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_basics    
        juce::juce_dsp             
        juce::juce_audio_processors
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

juce_generate_juce_header(Metronome)
