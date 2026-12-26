#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "ClipEngine.h"
#include "kit/Kit.h"

class ClipperProcessor : public juce::AudioProcessor
{
public:
    ClipperProcessor();
    void prepareToPlay(double, int) override; void releaseResources() override {} void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override; void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout& l) const override { const auto o = l.getMainOutputChannelSet(); return (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()) && l.getMainInputChannelSet() == o; }
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Clipper Claw"; }
    bool acceptsMidi() const override { return false; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram(int) override {} const juce::String getProgramName(int) override { return "Default"; } void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override; void setStateInformation(const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter("bypass"); }

    juce::AudioProcessorValueTreeState apvts; kit::Presets presets; cc::Engine engine; double rate = 48000;
    cc::Params params() const;
    static const juce::StringArray& keys();
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void run(juce::AudioBuffer<float>&, bool bypassed);
    std::atomic<float>*pIn, *pOut, *pCeil, *pKnee, *pDry, *pWet, *pShape, *pOs, *pByp, *pMatch;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ClipperProcessor)
};
