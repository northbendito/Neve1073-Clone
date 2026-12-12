#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

class Console1073AudioProcessor : public juce::AudioProcessor
{
public:
    Console1073AudioProcessor();
    ~Console1073AudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void updateFilters();

    double currentSampleRate = 44100.0;

    // 4x Oversampling para el previo/transformador
    juce::dsp::Oversampling<float> oversampling { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true };

    // Filtros de énfasis/de-énfasis para saturación de transformador en graves
    using Filter = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>>;
    Filter preEmphasisFilter;
    Filter deEmphasisFilter;

    // HPF 18 dB/oct (1er orden + 2do orden)
    Filter hpf1stOrder;
    Filter hpf2ndOrder;

    // Bandas de EQ
    Filter lowShelfFilter;
    Filter midBellFilter;
    Filter highShelfFilter;

    // Filtro sutil de ancho de banda analógico (Marinair roll-off)
    Filter analogBandwidthFilter;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Console1073AudioProcessor)
};
