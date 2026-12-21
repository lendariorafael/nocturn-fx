#pragma once
#include "DSP.h"
#include "PresetData.h"
#include <array>
#include <atomic>

class NocturnProcessor final : public juce::AudioProcessor
{
public:
    NocturnProcessor();
    juce::AudioProcessorValueTreeState state;
    static constexpr size_t scopeSize = 128;
    std::array<std::atomic<float>,scopeSize> scope {};
    std::atomic<float> peak { 0 };

    const juce::String getName() const override { return "NOCTURN FX"; }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void prepareToPlay (double, int) override;
    void releaseResources() override { dsp.reset(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int,const juce::String&) override {}
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    NocturnDSP dsp;
    std::array<std::atomic<float>*,8> raw {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NocturnProcessor)
};
