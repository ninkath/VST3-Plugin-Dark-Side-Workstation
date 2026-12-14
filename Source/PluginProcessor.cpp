#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

namespace
{
    enum { pModOn, pMode, pLevel, pBlend, pDepth, pRate, pSync, pDivision, pFuzzOn, pFuzzLevel, pFilter, pFuzz, pVoicing, pOrder };
    const char* const ids[] = { ParamIDs::modOn, ParamIDs::mode, ParamIDs::level, ParamIDs::blend, ParamIDs::depth, ParamIDs::rate,
                                ParamIDs::sync, ParamIDs::division, ParamIDs::fuzzOn, ParamIDs::fuzzLevel, ParamIDs::filter,
                                ParamIDs::fuzz, ParamIDs::voicing, ParamIDs::order };
}

AudioProcessorValueTreeState::ParameterLayout DarkSideProcessor::createParameterLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto knob = [] (const char* id, const char* name, float def)
    {
        return std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0.0f, 10.0f, 0.01f), def,
                                                      AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1); }));
    };
    auto onOff = [] (const char* id, const char* name, bool def)
    {
        return std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def);
    };
    auto choice = [] (const char* id, const char* name, StringArray items, int def)
    {
        return std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def);
    };

    layout.add (onOff  (ParamIDs::modOn, "Mod/Delay On", true));
    layout.add (choice (ParamIDs::mode, "Mode", { "Flange/Rotary", "Tape Delay", "Vibe/Phase" }, 0));
    layout.add (knob   (ParamIDs::level, "Level", 5.0f));
    layout.add (knob   (ParamIDs::blend, "Blend", 5.0f));
    layout.add (knob   (ParamIDs::depth, "Depth", 5.0f));
    layout.add (knob   (ParamIDs::rate,  "Rate",  4.0f));
    layout.add (onOff  (ParamIDs::sync,  "Sync", false));
    layout.add (choice (ParamIDs::division, "Division", { "1/4", "1/8 Dotted", "1/8", "Triplet" }, 1));
    layout.add (onOff  (ParamIDs::fuzzOn, "Fuzz On", true));
    layout.add (knob   (ParamIDs::fuzzLevel, "Fuzz Level", 5.0f));
    layout.add (knob   (ParamIDs::filter, "Filter", 6.0f));
    layout.add (knob   (ParamIDs::fuzz, "Fuzz", 6.0f));
    layout.add (choice (ParamIDs::voicing, "Mid Voicing", { "Flat", "Full", "Scoop" }, 0));
    layout.add (choice (ParamIDs::order, "Order", { "Fuzz > Mod/Delay", "Mod/Delay > Fuzz" }, 0));
    return layout;
}

DarkSideProcessor::DarkSideProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  AudioChannelSet::stereo(), true)
                          .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "DARKSIDE", createParameterLayout())
{
    for (size_t i = 0; i < raw.size(); ++i)
        raw[i] = apvts.getRawParameterValue (ids[i]);
    setCurrentProgram (0);
}

bool DarkSideProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    const auto mono = AudioChannelSet::mono(), stereo = AudioChannelSet::stereo();
    return (in == mono && (out == stereo || out == mono)) || (in == stereo && out == stereo);
}

DarkSideEngine::Settings DarkSideProcessor::readSettings() const
{
    auto v = [this] (int i) { return raw[(size_t) i]->load(); };
    DarkSideEngine::Settings s;
    s.modOn = v (pModOn) > 0.5f;   s.mode = roundToInt (v (pMode));
    s.level = v (pLevel);          s.blend = v (pBlend);   s.depth = v (pDepth);   s.rate = v (pRate);
    s.sync = v (pSync) > 0.5f;     s.division = roundToInt (v (pDivision));
    s.fuzzOn = v (pFuzzOn) > 0.5f; s.fuzzLevel = v (pFuzzLevel); s.filter = v (pFilter); s.fuzz = v (pFuzz);
    s.voicing = roundToInt (v (pVoicing));  s.order = roundToInt (v (pOrder));
    return s;
}

void DarkSideProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    maxBlock = jmax (32, samplesPerBlock);
    work.setSize (2, maxBlock);
    engine.setSettings (readSettings());
    engine.prepare (sampleRate, maxBlock);
    setLatencySamples (engine.getLatencySamples());
}

void DarkSideProcessor::reset()
{
    engine.reset();
}

void DarkSideProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    auto s = readSettings();
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                hostBpm = *bpm;
    s.bpm = hostBpm.load();
    engine.setSettings (s);

    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    const int total = buffer.getNumSamples();

    for (int start = 0; start < total; start += maxBlock)
    {
        const int n = jmin (maxBlock, total - start);
        work.copyFrom (0, 0, buffer, 0, start, n);
        work.copyFrom (1, 0, buffer, numIn > 1 ? 1 : 0, start, n);   // mono guitar feeds both sides
        engine.process (work, n);

        if (numOut > 1)
        {
            buffer.copyFrom (0, start, work, 0, 0, n);
            buffer.copyFrom (1, start, work, 1, 0, n);
        }
        else
        {
            buffer.clear (0, start, n);
            buffer.addFrom (0, start, work, 0, 0, n, 0.5f);
            buffer.addFrom (0, start, work, 1, 0, n, 0.5f);
        }
    }
}

void DarkSideProcessor::setCurrentProgram (int index)
{
    const auto& presets = getDarkSidePresets();
    currentPreset = jlimit (0, (int) presets.size() - 1, index);
    const auto& p = presets[(size_t) currentPreset];

    auto set = [this] (const char* id, float value)
    {
        if (auto* param = apvts.getParameter (id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (value));
            param->endChangeGesture();
        }
    };
    set (ParamIDs::modOn, p.modOn ? 1.0f : 0.0f);
    set (ParamIDs::mode, (float) p.mode);
    set (ParamIDs::level, p.level);
    set (ParamIDs::blend, p.blend);
    set (ParamIDs::depth, p.depth);
    set (ParamIDs::rate, p.rate);
    set (ParamIDs::sync, p.sync ? 1.0f : 0.0f);
    set (ParamIDs::division, (float) p.division);
    set (ParamIDs::fuzzOn, p.fuzzOn ? 1.0f : 0.0f);
    set (ParamIDs::fuzzLevel, p.fuzzLevel);
    set (ParamIDs::filter, p.filter);
    set (ParamIDs::fuzz, p.fuzz);
    set (ParamIDs::voicing, (float) p.voicing);
    set (ParamIDs::order, (float) p.order);

    apvts.state.setProperty ("preset", currentPreset, nullptr);
}

const String DarkSideProcessor::getProgramName (int index)
{
    const auto& presets = getDarkSidePresets();
    return isPositiveAndBelow (index, (int) presets.size()) ? String (presets[(size_t) index].name) : String();
}

void DarkSideProcessor::getStateInformation (MemoryBlock& destData)
{
    apvts.state.setProperty ("preset", currentPreset, nullptr);
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void DarkSideProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (ValueTree::fromXml (*xml));
            currentPreset = jlimit (0, getNumPrograms() - 1, (int) apvts.state.getProperty ("preset", 0));
        }
}

AudioProcessorEditor* DarkSideProcessor::createEditor()
{
    return new DarkSideEditor (*this);
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DarkSideProcessor();
}
