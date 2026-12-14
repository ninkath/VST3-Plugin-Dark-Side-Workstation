// Renders the Dark Side editor to a PNG. usage: DarkSide_Snapshot out.png [preset 0..7]
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outFile (argc > 1 ? argv[1] : "darkside.png");

    DarkSideProcessor proc;
    proc.setPlayConfigDetails (1, 2, 48000.0, 512);
    proc.setCurrentProgram (argc > 2 ? juce::String (argv[2]).getIntValue() : 0);
    proc.prepareToPlay (48000.0, 512);

    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditorAndMakeActive());
    ed->setSize (StompPanel::designWidth, StompPanel::designHeight);

    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    outFile.deleteFile();
    juce::FileOutputStream os (outFile);
    juce::PNGImageFormat().writeImageToStream (img, os);
    std::printf ("wrote %s, preset '%s', latency %d\n", outFile.getFullPathName().toRawUTF8(),
                 proc.getProgramName (proc.getCurrentProgram()).toRawUTF8(), proc.getLatencySamples());
    return 0;
}
