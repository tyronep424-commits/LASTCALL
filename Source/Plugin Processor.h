#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "EqModule.h"
#include "Presets.h"

//==============================================================================
namespace ParamID
{
    inline constexpr const char* eqOn       = "eq_on";
    inline constexpr const char* hpf        = "hpf";
    inline constexpr const char* lowMid     = "lowmid";
    inline constexpr const char* presence   = "presence";
    inline constexpr const char* air        = "air";
    inline constexpr const char* outputGain = "output";
}

//==============================================================================
class LastCallAudioProcessor : public juce::AudioProcessor
{
public:
    LastCallAudioProcessor();
    ~LastCallAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return JucePlugin_WantsMidiInput != 0; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; } // raise when reverb/delay are added

    // Factory presets are exposed to the host as "programs"
    int getNumPrograms() override { return (int) factoryPresets.size(); }
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Cached parameter pointers (safe to read on the audio thread)
    std::atomic<float>* eqOnParam       = nullptr;
    std::atomic<float>* hpfParam        = nullptr;
    std::atomic<float>* lowMidParam     = nullptr;
    std::atomic<float>* presenceParam   = nullptr;
    std::atomic<float>* airParam        = nullptr;
    std::atomic<float>* outputGainParam = nullptr;

    //==========================================================================
    // Signal chain, in processing order. Only the EQ exists so far.
    //
    //   1. Pitch correction   (TODO - adds latency, built last)
    //   2. EQ + Air           (done)
    //   3. FET compressor     (TODO)
    //   4. Opto compressor    (TODO)
    //   5. Delay              (TODO)
    //   6. Reverb             (TODO)
    EqModule eq;

    float previousOutputGain = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LastCallAudioProcessor)
};
