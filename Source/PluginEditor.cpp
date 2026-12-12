#include "PluginProcessor.h"
#include "PluginEditor.h"

Console1073AudioProcessorEditor::Console1073AudioProcessorEditor (Console1073AudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    auto setupKnob = [this] (juce::Slider& s, bool linearVertical = false)
    {
        s.setSliderStyle (linearVertical ? juce::Slider::LinearVertical : juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible (s);
    };

    setupKnob (preampKnob);
    setupKnob (highGainKnob);
    setupKnob (midGainKnob);
    setupKnob (lowGainKnob);
    setupKnob (faderSlider, true);
    setupKnob (outputKnob);

    auto setupCombo = [this] (juce::ComboBox& c, const juce::StringArray& items)
    {
        c.addItemList (items, 1);
        c.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (c);
    };

    setupCombo (hpfBox,     { "Off", "50 Hz", "80 Hz", "160 Hz", "300 Hz" });
    setupCombo (lowFreqBox, { "35 Hz", "60 Hz", "110 Hz", "220 Hz" });
    setupCombo (midFreqBox, { "360 Hz", "700 Hz", "1.6 kHz", "3.2 kHz", "4.8 kHz", "7.2 kHz" });

    eqlButton.setClickingTogglesState (true);
    phaseButton.setClickingTogglesState (true);
    powerButton.setClickingTogglesState (true);
    addAndMakeVisible (eqlButton);
    addAndMakeVisible (phaseButton);
    addAndMakeVisible (powerButton);

    auto& apvts = audioProcessor.apvts;
    preampAttach   = std::make_unique<SliderAttachment> (apvts, "preamp",   preampKnob);
    highGainAttach = std::make_unique<SliderAttachment> (apvts, "highGain", highGainKnob);
    lowGainAttach  = std::make_unique<SliderAttachment> (apvts, "lowGain",  lowGainKnob);
    midGainAttach  = std::make_unique<SliderAttachment> (apvts, "midGain",  midGainKnob);
    outputAttach   = std::make_unique<SliderAttachment> (apvts, "output",   outputKnob);
    faderAttach    = std::make_unique<SliderAttachment> (apvts, "output",   faderSlider);

    hpfAttach      = std::make_unique<ComboAttachment>  (apvts, "hpf",      hpfBox);
    lowFreqAttach  = std::make_unique<ComboAttachment>  (apvts, "lowFreq",  lowFreqBox);
    midFreqAttach  = std::make_unique<ComboAttachment>  (apvts, "midFreq",  midFreqBox);

    eqlAttach      = std::make_unique<ButtonAttachment> (apvts, "eqBypass", eqlButton);

    if (apvts.getParameter ("phase") != nullptr)
        phaseAttach = std::make_unique<ButtonAttachment> (apvts, "phase", phaseButton);

    if (apvts.getParameter ("power") != nullptr)
        powerAttach = std::make_unique<ButtonAttachment> (apvts, "power", powerButton);

    setSize (380, 740);
}

Console1073AudioProcessorEditor::~Console1073AudioProcessorEditor() {}

void Console1073AudioProcessorEditor::drawRotaryStyle (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour capColour)
{
    g.setColour (juce::Colour (0xff1a1d21));
    g.fillEllipse (area);
    g.setColour (capColour);
    g.fillEllipse (area.reduced (area.getWidth() * 0.22f));
    g.setColour (juce::Colours::white.withAlpha (0.85f));
    g.drawLine (area.getCentreX(), area.getCentreY(), area.getCentreX(), area.getY() + area.getHeight() * 0.14f, 2.2f);
}

void Console1073AudioProcessorEditor::drawPanelSections (juce::Graphics& g, juce::Rectangle<float> bounds)
{
    // Marco de madera cálida exterior
    juce::ColourGradient woodGrad (juce::Colour (0xffc89b66), bounds.getTopLeft(),
                                   juce::Colour (0xff8c6239), bounds.getBottomRight(), false);
    g.setGradientFill (woodGrad);
    g.fillRect (bounds);
    g.setColour (juce::Colour (0xff4a3118));
    g.drawRect (bounds, 3.0f);

    auto inner = bounds.reduced (24.0f);
    auto leftPanel  = inner.removeFromLeft (inner.getWidth() * 0.52f).reduced (4.0f);
    auto rightPanel = inner.reduced (4.0f);

    // Panel izquierdo azul oscuro estilo 1073
    g.setColour (juce::Colour (0xff243444));
    g.fillRoundedRectangle (leftPanel, 4.0f);

    // Panel derecho plateado cepillado
    juce::ColourGradient silverGrad (juce::Colour (0xffe2e5e9), rightPanel.getTopLeft(),
                                     juce::Colour (0xffadb4bc), rightPanel.getBottomLeft(), false);
    g.setGradientFill (silverGrad);
    g.fillRoundedRectangle (rightPanel, 4.0f);

    // Etiquetas superiores
    g.setColour (juce::Colours::white.withAlpha (0.9f));
    g.setFont (juce::Font (13.0f, juce::Font::bold));
    g.drawText ("PREAMP / EQ", leftPanel.removeFromTop (28.0f), juce::Justification::centred);
    g.drawText ("1073", leftPanel.removeFromBottom (24.0f), juce::Justification::centred);

    g.setColour (juce::Colour (0xff202428));
    g.drawText ("UAD STYLE RACK", rightPanel.removeFromTop (28.0f), juce::Justification::centred);
    g.drawText ("POWER", rightPanel.removeFromBottom (24.0f), juce::Justification::centred);
}

void Console1073AudioProcessorEditor::paint (juce::Graphics& g)
{
    auto full = getLocalBounds().toFloat();
    drawPanelSections (g, full);

    // Acentos visuales sobre las perillas principales
    drawRotaryStyle (g, preampKnob.getBounds().toFloat(),   juce::Colour (0xff8e2424));
    drawRotaryStyle (g, highGainKnob.getBounds().toFloat(), juce::Colour (0xff9aa2ab));
    drawRotaryStyle (g, midGainKnob.getBounds().toFloat(),  juce::Colour (0xff9aa2ab));
    drawRotaryStyle (g, lowGainKnob.getBounds().toFloat(),  juce::Colour (0xff9aa2ab));
    drawRotaryStyle (g, outputKnob.getBounds().toFloat(),   juce::Colour (0xff2b2f36));
}

void Console1073AudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (30);
    auto leftArea  = area.removeFromLeft (area.getWidth() * 0.52f).reduced (10);
    auto rightArea = area.reduced (12);

    preampKnob.setBounds   (leftArea.removeFromTop (96).withSizeKeepingCentre (74, 74));
    highGainKnob.setBounds (leftArea.removeFromTop (92).withSizeKeepingCentre (66, 66));

    auto midRow = leftArea.removeFromTop (96);
    midGainKnob.setBounds (midRow.removeFromLeft (midRow.getWidth() * 0.55f).withSizeKeepingCentre (66, 66));
    midFreqBox.setBounds  (midRow.withSizeKeepingCentre (76, 26));

    auto lowRow = leftArea.removeFromTop (96);
    lowGainKnob.setBounds (lowRow.removeFromLeft (lowRow.getWidth() * 0.55f).withSizeKeepingCentre (66, 66));
    lowFreqBox.setBounds  (lowRow.withSizeKeepingCentre (76, 26));

    auto hpfRow = leftArea.removeFromTop (92);
    hpfBox.setBounds      (hpfRow.withSizeKeepingCentre (110, 28));

    auto btnRow = leftArea.removeFromTop (44);
    eqlButton.setBounds   (btnRow.removeFromLeft (btnRow.getWidth() * 0.5f).reduced (4));
    phaseButton.setBounds (btnRow.reduced (4));

    auto bottomRight = rightArea.removeFromBottom (105);
    outputKnob.setBounds  (bottomRight.removeFromTop (64).withSizeKeepingCentre (54, 54));
    powerButton.setBounds (bottomRight.withSizeKeepingCentre (70, 26));

    faderSlider.setBounds (rightArea.reduced (16, 12));
}
