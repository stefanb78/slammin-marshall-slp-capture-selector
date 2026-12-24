#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class SlamminMarshallAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                  private juce::Timer
{
public:
    explicit SlamminMarshallAudioProcessorEditor(SlamminMarshallAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void refreshSelectorAvailability();
    void applyCurrentSelection();
    void timerCallback() override;

    SlamminMarshallAudioProcessor& processor;
    juce::Label title, status, filename, masterLabel, presenceLabel, depthLabel;
    juce::TextButton chooseFolder { "Choose capture folder" };
    juce::TextButton rescan { "Rescan" };
    juce::TextButton favouriteButton { "☆ Favourite" };
    juce::ComboBox master, presence, depth;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SlamminMarshallAudioProcessorEditor)
};
