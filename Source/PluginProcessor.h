#pragma once

#include "Dsp/Engine.h"
#include "Dsp/Params.h"

#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>

namespace mb
{

class Processor : public juce::AudioProcessor
{
public:
    Processor();
    ~Processor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ModBank"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& dest) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void selectSlot (int slot);
    void copyToOtherSlot();
    int activeSlotIndex() const { return activeSlot; }

    juce::AudioProcessorValueTreeState apvts;
    Engine& dsp() { return engine; }

    float lampInput() const { return engine.meterInput(); }
    float lampOutput() const { return engine.meterOutput(); }
    float lampAdsr() const { return engine.meterAdsr(); }
    float lampFollower() const { return engine.meterFollower(); }
    float lampAr() const { return engine.meterAr(); }
    float lampLfo() const { return engine.meterLfo(); }
    float lampTrack() const { return engine.meterTrack(); }
    bool lampSync() const { return engine.meterSync(); }
    bool lampGate() const { return engine.meterGate(); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    Params readParams() const;
    void renderChunk (juce::AudioBuffer<float>& buffer, int start, int num);
    void applyMidi (const juce::MidiMessage& msg);
    void rememberActiveSlot();

    Engine engine;
    std::atomic<float>* atoms[64] {};
    int program = 0;
    int activeSlot = 0;
    bool applyingProgram = false;
    juce::ValueTree slotA, slotB;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};

} // namespace mb
