#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include <memory>
#include <mutex>
#include <thread>

#include "CaptureCatalog.h"

class SlamminMarshallAudioProcessor final : public juce::AudioProcessor
{
public:
    SlamminMarshallAudioProcessor();
    ~SlamminMarshallAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destinationData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    void chooseCaptureFolder();
    void rescanCaptures();
    const std::vector<slammin::CaptureEntry>& getCaptures() const noexcept { return captures; }
    juce::String getFolderPath() const { return captureFolder.getFullPathName(); }
    juce::String getStatus() const { return status; }

private:
    juce::File captureFolder;
    std::vector<slammin::CaptureEntry> captures;
    juce::String status { "NAM engine integration pending" };
    juce::AudioProcessorValueTreeState parameters;
    juce::ValueTree projectState { "SLAMMIN_STATE" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SlamminMarshallAudioProcessor)
};
