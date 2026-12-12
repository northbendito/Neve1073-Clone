#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

Console1073AudioProcessor::Console1073AudioProcessor()
    : AudioProcessor (BusesProperties()
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

Console1073AudioProcessor::~Console1073AudioProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout Console1073AudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Preamp Drive (0 a +30 dB de empuje)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "preamp", "Preamp Drive", juce::NormalisableRange<float> (0.0f, 30.0f, 0.1f), 6.0f));

    // HPF Selector (Off, 50, 80, 160, 300 Hz)
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "hpf", "HPF", juce::StringArray { "Off", "50 Hz", "80 Hz", "160 Hz", "300 Hz" }, 0));

    // Low Shelf Freq & Gain
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "lowFreq", "Low Freq", juce::StringArray { "35 Hz", "60 Hz", "110 Hz", "220 Hz" }, 1));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "lowGain", "Low Gain", juce::NormalisableRange<float> (-16.0f, 16.0f, 0.1f), 0.0f));

    // Mid Bell Freq & Gain
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "midFreq", "Mid Freq", juce::StringArray { "360 Hz", "700 Hz", "1.6 kHz", "3.2 kHz", "4.8 kHz", "7.2 kHz" }, 3));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "midGain", "Mid Gain", juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f), 0.0f));

    // High Shelf (Fijo en 12 kHz)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "highGain", "High 12kHz", juce::NormalisableRange<float> (-16.0f, 16.0f, 0.1f), 0.0f));

    // Output Trim (-24 a +12 dB)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "output", "Output Trim", juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f));

    // Bypass EQ
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        "eqBypass", "EQ Bypass", false));

    return { params.begin(), params.end() };
}

const juce::String Console1073AudioProcessor::getName() const { return JucePlugin_Name; }
bool Console1073AudioProcessor::acceptsMidi() const { return false; }
bool Console1073AudioProcessor::producesMidi() const { return false; }
bool Console1073AudioProcessor::isMidiEffect() const { return false; }
double Console1073AudioProcessor::getTailLengthSeconds() const { return 0.0; }
int Console1073AudioProcessor::getNumPrograms() { return 1; }
int Console1073AudioProcessor::getCurrentProgram() { return 0; }
void Console1073AudioProcessor::setCurrentProgram (int) {}
const juce::String Console1073AudioProcessor::getProgramName (int) { return {}; }
void Console1073AudioProcessor::changeProgramName (int, const juce::String&) {}

void Console1073AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32> (getTotalNumOutputChannels());

    oversampling.initProcessing (static_cast<size_t> (samplesPerBlock));

    // Énfasis en graves antes de saturar (4x sample rate)
    juce::dsp::ProcessSpec osSpec = spec;
    osSpec.sampleRate = sampleRate * 4.0;
    osSpec.maximumBlockSize = static_cast<juce::uint32> (samplesPerBlock * 4);

    preEmphasisFilter.prepare (osSpec);
    deEmphasisFilter.prepare (osSpec);
    *preEmphasisFilter.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (osSpec.sampleRate, 140.0f, 0.7f, juce::Decibels::decibelsToGain (3.5f));
    *deEmphasisFilter.state  = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (osSpec.sampleRate, 140.0f, 0.7f, juce::Decibels::decibelsToGain (-3.5f));

    hpf1stOrder.prepare (spec);
    hpf2ndOrder.prepare (spec);
    lowShelfFilter.prepare (spec);
    midBellFilter.prepare (spec);
    highShelfFilter.prepare (spec);
    analogBandwidthFilter.prepare (spec);

    float nyquistSafe = std::min (26000.0f, static_cast<float> (sampleRate * 0.48));
    *analogBandwidthFilter.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, nyquistSafe, 0.65f);

    updateFilters();
}

void Console1073AudioProcessor::releaseResources()
{
    oversampling.reset();
}

bool Console1073AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet();
}

static float readParam (const juce::AudioProcessorValueTreeState& state, const juce::String& id, float fallback)
{
    if (auto* p = state.getRawParameterValue (id))
        return p->load (std::memory_order_relaxed);
    return fallback;
}

void Console1073AudioProcessor::updateFilters()
{
    // 1. HPF (18 dB/oct escalonado)
    int hpfIndex = static_cast<int> (readParam (apvts, "hpf", 0.0f));
    const float hpfFreqs[] = { 10.0f, 50.0f, 80.0f, 160.0f, 300.0f };
    float hpfFreq = hpfFreqs[juce::jlimit (0, 4, hpfIndex)];

    if (hpfIndex > 0)
    {
        *hpf1stOrder.state = *juce::dsp::IIR::Coefficients<float>::makeFirstOrderHighPass (currentSampleRate, hpfFreq);
        // Q = 0.88 imita el ligero realce resonante del inductor Neve antes del corte
        *hpf2ndOrder.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (currentSampleRate, hpfFreq, 0.88f);
    }

    // 2. Low Shelf
    int lowIndex = static_cast<int> (readParam (apvts, "lowFreq", 1.0f));
    const float lowFreqs[] = { 35.0f, 60.0f, 110.0f, 220.0f };
    float lowGainDb = readParam (apvts, "lowGain", 0.0f);
    *lowShelfFilter.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (
        currentSampleRate, lowFreqs[juce::jlimit (0, 3, lowIndex)], 0.62f, juce::Decibels::decibelsToGain (lowGainDb));

    // 3. Mid Bell con Q Proporcional
    int midIndex = static_cast<int> (readParam (apvts, "midFreq", 3.0f));
    const float midFreqs[] = { 360.0f, 700.0f, 1600.0f, 3200.0f, 4800.0f, 7200.0f };
    float midGainDb = readParam (apvts, "midGain", 0.0f);
    float proportionalQ = 0.65f + (0.11f * std::abs (midGainDb));
    *midBellFilter.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
        currentSampleRate, midFreqs[juce::jlimit (0, 5, midIndex)], proportionalQ, juce::Decibels::decibelsToGain (midGainDb));

    // 4. High Shelf fijo en 12 kHz (curva ancha y sedosa)
    float highGainDb = readParam (apvts, "highGain", 0.0f);
    *highShelfFilter.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (
        currentSampleRate, 12000.0f, 0.56f, juce::Decibels::decibelsToGain (highGainDb));
}

void Console1073AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    updateFilters();

    float preampDb = readParam (apvts, "preamp", 6.0f);
    float driveLinear = juce::Decibels::decibelsToGain (preampDb * 0.65f);
    // Auto-compensación parcial para mantener el nivel manejable al empujar el previo
    float autoComp = juce::Decibels::decibelsToGain (-preampDb * 0.48f);

    bool eqBypassed = readParam (apvts, "eqBypass", 0.0f) > 0.5f;
    int hpfIndex = static_cast<int> (readParam (apvts, "hpf", 0.0f));
    float outputGain = juce::Decibels::decibelsToGain (readParam (apvts, "output", 0.0f));

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);

    // --- ETAPA 1: PREVIO Y TRANSFORMADOR (CON 4X OVERSAMPLING) ---
    auto osBlock = oversampling.processSamplesUp (block);
    juce::dsp::ProcessContextReplacing<float> osContext (osBlock);

    preEmphasisFilter.process (osContext);

    for (size_t ch = 0; ch < osBlock.getNumChannels(); ++ch)
    {
        auto* data = osBlock.getChannelPointer (ch);
        for (size_t i = 0; i < osBlock.getNumSamples(); ++i)
        {
            float x = data[i] * driveLinear;
            // Modelado asimétrico Clase A + Transformador Marinair (armónicos pares + impares)
            float asym = x + 0.14f * (x * x);
            float saturated = std::tanh (asym) - 0.12f * std::tanh (x * 0.5f);
            data[i] = saturated * autoComp;
        }
    }

    deEmphasisFilter.process (osContext);
    oversampling.processSamplesDown (block);

    // --- ETAPA 2: ECUALIZACIÓN 1073 ---
    if (! eqBypassed)
    {
        if (hpfIndex > 0)
        {
            hpf1stOrder.process (context);
            hpf2ndOrder.process (context);
        }

        lowShelfFilter.process (context);
        midBellFilter.process (context);
        highShelfFilter.process (context);
    }

    // --- ETAPA 3: TRANSFORMADOR DE SALIDA Y TRIM ---
    analogBandwidthFilter.process (context);
    buffer.applyGain (outputGain);
}

bool Console1073AudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* Console1073AudioProcessor::createEditor()
{
    return new Console1073AudioProcessorEditor (*this);
}

void Console1073AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void Console1073AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Console1073AudioProcessor();
}
