#include "PluginProcessor.h"
#include "PluginEditor.h"

void MarconiLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                           juce::Slider& slider)
{
    auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (6.0f);
    auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    auto toAngle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    auto centre = bounds.getCentre();

    auto knobColour = slider.findColour (juce::Slider::rotarySliderFillColourId);

    // Sombra base
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (centre.x - radius + 2.0f, centre.y - radius + 3.0f, radius * 2.0f, radius * 2.0f);

    // Cuerpo de la perilla estilo Marconi
    g.setColour (knobColour);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    // Borde metálico
    g.setColour (juce::Colour (0xffd0d5dd));
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.5f);

    // Tapa central plateada
    float capRadius = radius * 0.42f;
    g.setColour (juce::Colour (0xff98a2b3));
    g.fillEllipse (centre.x - capRadius, centre.y - capRadius, capRadius * 2.0f, capRadius * 2.0f);

    // Línea indicadora blanca
    juce::Path p;
    float pointerLength = radius * 0.88f;
    float pointerThickness = 3.0f;
    p.addRectangle (-pointerThickness * 0.5f, -pointerLength, pointerThickness, pointerLength * 0.65f);
    p.applyTransform (juce::AffineTransform::rotation (toAngle).translated (centre.x, centre.y));

    g.setColour (juce::Colours::white);
    g.fillPath (p);
}

Console1073AudioProcessorEditor::Console1073AudioProcessorEditor (Console1073AudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&marconiLNF);

    // Perillas estilo Neve clásico (Rojo = Previo, Azul = EQ, Gris = Output)
    setupRotary (preampSlider,   preampLabel, "PREAMP",     juce::Colour (0xffb42318));
    setupRotary (lowGainSlider,  lowLabel,    "LOW SHELF",  juce::Colour (0xff1d4ed8));
    setupRotary (midGainSlider,  midLabel,    "MID BELL",   juce::Colour (0xff1d4ed8));
    setupRotary (highGainSlider, highLabel,   "HIGH 12kHz", juce::Colour (0xff1d4ed8));
    setupRotary (outputSlider,   outputLabel, "OUTPUT",     juce::Colour (0xff344054));

    // Selectores de frecuencia
    hpfBox.addItemList ({ "HPF: Off", "50 Hz", "80 Hz", "160 Hz", "300 Hz" }, 1);
    lowFreqBox.addItemList ({ "35 Hz", "60 Hz", "110 Hz", "220 Hz" }, 1);
    midFreqBox.addItemList ({ "360 Hz", "700 Hz", "1.6 kHz", "3.2 kHz", "4.8 kHz", "7.2 kHz" }, 1);

    for (auto* box : { &hpfBox, &lowFreqBox, &midFreqBox })
    {
        box->setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff1f2937));
        box->setColour (juce::ComboBox::textColourId, juce::Colours::white);
        box->setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff4b5563));
        addAndMakeVisible (box);
    }

    hpfLabel.setText ("HIGH PASS", juce::dontSendNotification);
    hpfLabel.setJustificationType (juce::Justification::centred);
    hpfLabel.setColour (juce::Label::textColourId, juce::Colour (0xffe5e7eb));
    hpfLabel.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    addAndMakeVisible (hpfLabel);

    eqBypassButton.setColour (juce::ToggleButton::textColourId, juce::Colours::white);
    eqBypassButton.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffef4444));
    addAndMakeVisible (eqBypassButton);

    // Enlaces APVTS
    preampAtt   = std::make_unique<SliderAttachment> (audioProcessor.apvts, "preamp", preampSlider);
    lowGainAtt  = std::make_unique<SliderAttachment> (audioProcessor.apvts, "lowGain", lowGainSlider);
    midGainAtt  = std::make_unique<SliderAttachment> (audioProcessor.apvts, "midGain", midGainSlider);
    highGainAtt = std::make_unique<SliderAttachment> (audioProcessor.apvts, "highGain", highGainSlider);
    outputAtt   = std::make_unique<SliderAttachment> (audioProcessor.apvts, "output", outputSlider);

    hpfAtt      = std::make_unique<ComboAttachment> (audioProcessor.apvts, "hpf", hpfBox);
    lowFreqAtt  = std::make_unique<ComboAttachment> (audioProcessor.apvts, "lowFreq", lowFreqBox);
    midFreqAtt  = std::make_unique<ComboAttachment> (audioProcessor.apvts, "midFreq", midFreqBox);
    eqBypassAtt = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "eqBypass", eqBypassButton);

    setSize (780, 290);
}

Console1073AudioProcessorEditor::~Console1073AudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void Console1073AudioProcessorEditor::setupRotary (juce::Slider& slider, juce::Label& label,
                                                  const juce::String& text, juce::Colour knobColour)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 20);
    slider.setColour (juce::Slider::rotarySliderFillColourId, knobColour);
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (slider);

    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setColour (juce::Label::textColourId, juce::Colour (0xffe5e7eb));
    label.setFont (juce::FontOptions (12.5f, juce::Font::bold));
    addAndMakeVisible (label);
}

void Console1073AudioProcessorEditor::paint (juce::Graphics& g)
{
    // Chasis azul grisáceo clásico Neve 1073
    g.fillAll (juce::Colour (0xff2b3a4a));

    // Marco metálico exterior
    g.setColour (juce::Colour (0xff1a242f));
    g.drawRect (getLocalBounds(), 4);

    // Barra superior de marca
    g.setColour (juce::Colour (0xff1e293b));
    g.fillRect (4, 4, getWidth() - 8, 42);

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText ("CONSOLE 1073  |  CLASS-A PREAMP & INDUCTOR EQ", 20, 10, 520, 30, juce::Justification::centredLeft);

    // Líneas divisoras de sección
    g.setColour (juce::Colour (0xff475569));
    g.drawLine (145.0f, 55.0f, 145.0f, 270.0f, 1.5f);
    g.drawLine (635.0f, 55.0f, 635.0f, 270.0f, 1.5f);
}

void Console1073AudioProcessorEditor::resized()
{
    int topY = 60;
    int colW = 120;

    // Botón Bypass EQ en la cabecera (nota: parameter false = EQ activo, true = bypass)
    eqBypassButton.setButtonText ("BYPASS EQ");
    eqBypassButton.setBounds (getWidth() - 120, 12, 105, 26);

    // Sección 1: Preamp
    preampLabel.setBounds (15, topY, colW, 20);
    preampSlider.setBounds (15, topY + 25, colW, 115);

    // Sección 2: HPF
    hpfLabel.setBounds (155, topY, 105, 20);
    hpfBox.setBounds (160, topY + 65, 95, 28);

    // Sección 3: Low Shelf
    lowLabel.setBounds (275, topY, colW, 20);
    lowGainSlider.setBounds (275, topY + 25, colW, 115);
    lowFreqBox.setBounds (290, topY + 150, 90, 26);

    // Sección 4: Mid Bell
    midLabel.setBounds (400, topY, colW, 20);
    midGainSlider.setBounds (400, topY + 25, colW, 115);
    midFreqBox.setBounds (415, topY + 150, 90, 26);

    // Sección 5: High Shelf 12kHz
    highLabel.setBounds (520, topY, 110, 20);
    highGainSlider.setBounds (520, topY + 25, 110, 115);

    // Sección 6: Output
    outputLabel.setBounds (645, topY, colW, 20);
    outputSlider.setBounds (645, topY + 25, colW, 115);
}
