#include "PluginEditor.h"

SlamminMarshallAudioProcessorEditor::SlamminMarshallAudioProcessorEditor(
    SlamminMarshallAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(560, 360);
    title.setText("SLAMMIN' MARSHALL SLP", juce::dontSendNotification);
    title.setJustificationType(juce::Justification::centred);
    title.setFont(juce::Font(juce::FontOptions(24.0f, juce::Font::bold)));
    addAndMakeVisible(title);

    status.setText(processor.getStatus(), juce::dontSendNotification);
    status.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(status);

    addAndMakeVisible(chooseFolder);
    chooseFolder.onClick = [this] { processor.chooseCaptureFolder(); };

    addAndMakeVisible(rescan);
    rescan.onClick = [this]
    {
        processor.rescanCaptures();
        status.setText(processor.getStatus(), juce::dontSendNotification);
    };

    master.addItem("Master Volume 5", 1);
    master.addItem("Master Volume 10", 2);
    master.setSelectedId(1);
    addAndMakeVisible(master);

    for (int i = 0; i <= 9; ++i)
    {
        presence.addItem(juce::String(i), i + 1);
        depth.addItem(juce::String(i), i + 1);
    }
    presence.setSelectedId(1);
    depth.setSelectedId(1);
    addAndMakeVisible(presence);
    addAndMakeVisible(depth);
}

void SlamminMarshallAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff171717));
    g.setColour(juce::Colour(0xffd6d0c3));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(8.0f), 10.0f, 1.5f);
    g.setColour(juce::Colour(0xffb87333));
    g.drawLine(24.0f, 62.0f, (float)getWidth() - 24.0f, 62.0f, 2.0f);
    g.setColour(juce::Colours::white);
    g.setFont(14.0f);
    g.drawText("CAPTURE SELECTOR  •  DEVELOPMENT BUILD", 0, 72, getWidth(), 22,
               juce::Justification::centred);
    g.drawText("Master Volume", 54, 132, 140, 24, juce::Justification::left);
    g.drawText("Presence", 54, 194, 140, 24, juce::Justification::left);
    g.drawText("Depth", 54, 244, 140, 24, juce::Justification::left);
}

void SlamminMarshallAudioProcessorEditor::resized()
{
    title.setBounds(24, 16, getWidth() - 48, 42);
    status.setBounds(20, getHeight() - 72, getWidth() - 40, 24);
    chooseFolder.setBounds(54, 94, 210, 30);
    rescan.setBounds(278, 94, 110, 30);
    master.setBounds(220, 130, 220, 28);
    presence.setBounds(220, 190, 220, 28);
    depth.setBounds(220, 240, 220, 28);
}
