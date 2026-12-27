#pragma once

#include "PluginProcessor.h"

//==============================================================================
class LastCallAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit LastCallAudioProcessorEditor (LastCallAudioProcessor&);
    ~LastCallAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<SliderAttachment> attachment;
    };

    void setupKnob (Knob& knob, const juce::String& text,
                    const char* paramId, const juce::String& suffix);

    LastCallAudioProcessor& processor;

    Knob hpf, lowMid, presence, air, output;

    juce::ComboBox presetBox;

    juce::ToggleButton eqOnButton { "EQ On" };
    std::unique_ptr<ButtonAttachment> eqOnAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LastCallAudioProcessorEditor)
};
