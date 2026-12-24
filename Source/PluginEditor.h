#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class SlamminMarshallAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit SlamminMarshallAudioProcessorEditor(SlamminMarshallAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    SlamminMarshallAudioProcessor& processor;
    juce::Label title, status;
    juce::TextButton chooseFolder { "Choose capture folder" };
    juce::TextButton rescan { "Rescan" };
    juce::ComboBox master, presence, depth;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SlamminMarshallAudioProcessorEditor)
};
