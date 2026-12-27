#include "PluginEditor.h"

//==============================================================================
LastCallAudioProcessorEditor::LastCallAudioProcessorEditor (LastCallAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setupKnob (hpf,      "High-Pass",   ParamID::hpf,        " Hz");
    setupKnob (lowMid,   "Low-Mid Cut", ParamID::lowMid,     " dB");
    setupKnob (presence, "Presence",    ParamID::presence,   " dB");
    setupKnob (air,      "Air",         ParamID::air,        " dB");
    setupKnob (output,   "Output",      ParamID::outputGain, " dB");

    // Preset dropdown, grouped by category
    juce::String lastCategory;

    for (size_t i = 0; i < factoryPresets.size(); ++i)
    {
        const juce::String category (factoryPresets[i].category);

        if (category.isNotEmpty() && category != lastCategory)
            presetBox.addSectionHeading (category);

        lastCategory = category;
        presetBox.addItem (factoryPresets[i].name, (int) i + 1);   // item ids start at 1
    }

    presetBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        processor.setCurrentProgram (presetBox.getSelectedId() - 1);
    };
    addAndMakeVisible (presetBox);

    addAndMakeVisible (eqOnButton);
    eqOnAttachment = std::make_unique<ButtonAttachment> (processor.apvts, ParamID::eqOn, eqOnButton);

    setSize (560, 260);
}

void LastCallAudioProcessorEditor::setupKnob (Knob& knob, const juce::String& text,
                                              const char* paramId, const juce::String& suffix)
{
    knob.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    knob.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
    knob.slider.setTextValueSuffix (suffix);
    addAndMakeVisible (knob.slider);

    knob.label.setText (text, juce::dontSendNotification);
    knob.label.setJustificationType (juce::Justification::centred);
    knob.label.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (knob.label);

    knob.attachment = std::make_unique<SliderAttachment> (processor.apvts, paramId, knob.slider);
}

//==============================================================================
void LastCallAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1b1d22));

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("LAST CALL", 16, 8, 200, 30, juce::Justification::centredLeft);
}

void LastCallAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (12);

    auto header = area.removeFromTop (36);
    eqOnButton.setBounds (header.removeFromRight (100));
    header.removeFromLeft (170);                       // room for the title
    presetBox.setBounds (header.removeFromLeft (220).reduced (0, 4));

    area.removeFromTop (8);

    const int knobWidth = area.getWidth() / 5;

    for (auto* k : { &hpf, &lowMid, &presence, &air, &output })
    {
        auto cell = area.removeFromLeft (knobWidth);
        k->label.setBounds (cell.removeFromTop (22));
        k->slider.setBounds (cell.reduced (4));
    }
}
