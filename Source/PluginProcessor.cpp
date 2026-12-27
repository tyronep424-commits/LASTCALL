#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout LastCallAudioProcessor::createParameterLayout()
{
    using Range = juce::NormalisableRange<float>;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamID::eqOn, 1 }, "EQ On", true));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::hpf, 1 }, "High-Pass",
        Range (20.0f, 300.0f, 1.0f, 0.4f), 80.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::lowMid, 1 }, "Low-Mid Cut",
        Range (-9.0f, 0.0f, 0.1f), 0.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::presence, 1 }, "Presence",
        Range (-6.0f, 6.0f, 0.1f), 0.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::air, 1 }, "Air",
        Range (0.0f, 12.0f, 0.1f), 0.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::outputGain, 1 }, "Output",
        Range (-12.0f, 12.0f, 0.1f), 0.0f));

    return layout;
}

//==============================================================================
LastCallAudioProcessor::LastCallAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createParameterLayout())
{
    eqOnParam       = apvts.getRawParameterValue (ParamID::eqOn);
    hpfParam        = apvts.getRawParameterValue (ParamID::hpf);
    lowMidParam     = apvts.getRawParameterValue (ParamID::lowMid);
    presenceParam   = apvts.getRawParameterValue (ParamID::presence);
    airParam        = apvts.getRawParameterValue (ParamID::air);
    outputGainParam = apvts.getRawParameterValue (ParamID::outputGain);
}

//==============================================================================
void LastCallAudioProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    eq.prepare (sampleRate);
    previousOutputGain = juce::Decibels::decibelsToGain (outputGainParam->load());

    // Everything so far is zero-latency. When pitch correction is added,
    // report its latency here with setLatencySamples().
    setLatencySamples (0);
}

bool LastCallAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return out == layouts.getMainInputChannelSet();
}

void LastCallAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int ch = numIn; ch < numOut; ++ch)
        buffer.clear (ch, 0, numSamples);

    // 2. EQ + Air
    EqParams p;
    p.on         = eqOnParam->load() > 0.5f;
    p.hpfHz      = hpfParam->load();
    p.lowMidDb   = lowMidParam->load();
    p.presenceDb = presenceParam->load();
    p.airDb      = airParam->load();

    eq.update (p);
    eq.process (buffer);

    // (FET comp, opto comp, delay, reverb go here, in that order)

    // Output gain, ramped across the block to avoid zipper noise
    const float newGain = juce::Decibels::decibelsToGain (outputGainParam->load());
    buffer.applyGainRamp (0, numSamples, previousOutputGain, newGain);
    previousOutputGain = newGain;
}

//==============================================================================
// Presets
int LastCallAudioProcessor::getCurrentProgram()
{
    return (int) apvts.state.getProperty ("presetIndex", 0);
}

const juce::String LastCallAudioProcessor::getProgramName (int index)
{
    if (juce::isPositiveAndBelow (index, (int) factoryPresets.size()))
        return factoryPresets[(size_t) index].name;

    return {};
}

void LastCallAudioProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) factoryPresets.size()))
        return;

    const auto& preset = factoryPresets[(size_t) index];

    auto setParam = [this] (const char* id, float value)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (value));
    };

    setParam (ParamID::eqOn,       1.0f);
    setParam (ParamID::hpf,        preset.hpfHz);
    setParam (ParamID::lowMid,     preset.lowMidDb);
    setParam (ParamID::presence,   preset.presenceDb);
    setParam (ParamID::air,        preset.airDb);
    setParam (ParamID::outputGain, preset.outputDb);

    // Remembered in the saved state so the menu shows the right preset on reload
    apvts.state.setProperty ("presetIndex", index, nullptr);
}

//==============================================================================
juce::AudioProcessorEditor* LastCallAudioProcessor::createEditor()
{
    return new LastCallAudioProcessorEditor (*this);
}

void LastCallAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void LastCallAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LastCallAudioProcessor();
}
