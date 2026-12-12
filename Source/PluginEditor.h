#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class MarconiLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override;
};

class Console1073AudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    Console1073AudioProcessorEditor (Console1073AudioProcessor&);
    ~Console1073AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    Console1073AudioProcessor& audioProcessor;
    MarconiLookAndFeel marconiLNF;

    juce::Slider preampSlider, lowGainSlider, midGainSlider, highGainSlider, outputSlider;
    juce::ComboBox hpfBox, lowFreqBox, midFreqBox;
    juce::ToggleButton eqBypassButton { "EQ IN" };

    juce::Label preampLabel, hpfLabel, lowLabel, midLabel, highLabel, outputLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> preampAtt, lowGainAtt, midGainAtt, highGainAtt, outputAtt;
    std::unique_ptr<ComboAttachment>  hpfAtt, lowFreqAtt, midFreqAtt;
    std::unique_ptr<ButtonAttachment> eqBypassAtt;

    void setupRotary (juce::Slider& slider, juce::Label& label, const juce::String& text, juce::Colour knobColour);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Console1073AudioProcessorEditor)
};
