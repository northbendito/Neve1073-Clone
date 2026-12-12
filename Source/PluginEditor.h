#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class Console1073AudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit Console1073AudioProcessorEditor (Console1073AudioProcessor&);
    ~Console1073AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    Console1073AudioProcessor& audioProcessor;

    juce::Slider preampKnob;
    juce::Slider highGainKnob;
    juce::ComboBox midFreqBox;
    juce::Slider midGainKnob;
    juce::ComboBox lowFreqBox;
    juce::Slider lowGainKnob;
    juce::ComboBox hpfBox;
    juce::Slider faderSlider;
    juce::Slider outputKnob;

    juce::TextButton eqlButton { "EQL" };
    juce::TextButton phaseButton { "PHASE" };
    juce::TextButton powerButton { "ON" };

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> preampAttach;
    std::unique_ptr<SliderAttachment> highGainAttach;
    std::unique_ptr<ComboAttachment>  midFreqAttach;
    std::unique_ptr<SliderAttachment> midGainAttach;
    std::unique_ptr<ComboAttachment>  lowFreqAttach;
    std::unique_ptr<SliderAttachment> lowGainAttach;
    std::unique_ptr<ComboAttachment>  hpfAttach;
    std::unique_ptr<SliderAttachment> faderAttach;
    std::unique_ptr<SliderAttachment> outputAttach;

    std::unique_ptr<ButtonAttachment> eqlAttach;
    std::unique_ptr<ButtonAttachment> phaseAttach;
    std::unique_ptr<ButtonAttachment> powerAttach;

    void drawPanelSections (juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawRotaryStyle (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour capColour);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Console1073AudioProcessorEditor)
};
