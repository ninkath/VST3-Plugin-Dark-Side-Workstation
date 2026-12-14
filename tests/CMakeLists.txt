set(DSP ../Source/DSP/Engine.cpp ../Source/DSP/OpAmpFuzz.cpp ../Source/DSP/Modulation.cpp)

juce_add_console_app(DarkSide_EngineTest PRODUCT_NAME "DarkSide_EngineTest")
target_sources(DarkSide_EngineTest PRIVATE EngineTest.cpp ${DSP})
target_compile_definitions(DarkSide_EngineTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(DarkSide_EngineTest PRIVATE juce::juce_dsp juce::juce_recommended_config_flags)

juce_add_console_app(DarkSide_Snapshot PRODUCT_NAME "DarkSide_Snapshot")
target_sources(DarkSide_Snapshot PRIVATE Snapshot.cpp ${DSP}
    ../Source/PluginProcessor.cpp ../Source/PluginEditor.cpp
    ../Source/GUI/StompLookAndFeel.cpp ../Source/GUI/StompComponents.cpp)
target_include_directories(DarkSide_Snapshot PRIVATE ../Source)
target_compile_definitions(DarkSide_Snapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(DarkSide_Snapshot PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
