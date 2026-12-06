#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PitchEngine.h"

class GvTuneLiteProcessor : public juce::AudioProcessor
{
public:
    GvTuneLiteProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Gv Tune Lite"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    PitchEngine engine;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    std::atomic<float>* keyParam   = nullptr;
    std::atomic<float>* scaleParam = nullptr;
    std::atomic<float>* tuneParam  = nullptr;
    std::atomic<float>* mixParam   = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GvTuneLiteProcessor)
};
