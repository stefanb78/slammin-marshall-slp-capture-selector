#include "PluginEditor.h"

SlamminMarshallAudioProcessorEditor::SlamminMarshallAudioProcessorEditor(
    SlamminMarshallAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(600, 390);

    title.setText("SLAMMIN' MARSHALL SLP", juce::dontSendNotification);
    title.setJustificationType(juce::Justification::centred);
    title.setFont(juce::Font(juce::FontOptions(25.0f, juce::Font::bold)));
    addAndMakeVisible(title);

    masterLabel.setText("MASTER VOLUME", juce::dontSendNotification);
    presenceLabel.setText("PRESENCE", juce::dontSendNotification);
    depthLabel.setText("DEPTH", juce::dontSendNotification);
    for (auto* label : { &masterLabel, &presenceLabel, &depthLabel })
    {
        label->setColour(juce::Label::textColourId, juce::Colour(0xffd9cbb5));
        label->setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
        addAndMakeVisible(*label);
    }

    filename.setJustificationType(juce::Justification::centred);
    filename.setColour(juce::Label::textColourId, juce::Colour(0xffe1b77e));
    addAndMakeVisible(filename);

    status.setJustificationType(juce::Justification::centred);
    status.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible(status);

    addAndMakeVisible(chooseFolder);
    chooseFolder.onClick = [this] { processor.chooseCaptureFolder(); };

    addAndMakeVisible(rescan);
    rescan.onClick = [this]
    {
        processor.rescanCaptures();
        refreshSelectorAvailability();
    };

    addAndMakeVisible(favouriteButton);
    favouriteButton.onClick = [this]
    {
        processor.toggleCurrentFavourite();
        timerCallback();
    };

    master.addItem("5", 1);
    master.addItem("10", 2);
    master.onChange = [this]
    {
        refreshSelectorAvailability();
        applyCurrentSelection();
    };
    addAndMakeVisible(master);

    for (int i = 0; i <= 9; ++i)
    {
        presence.addItem(juce::String(i), i + 1);
        depth.addItem(juce::String(i), i + 1);
    }
    presence.onChange = [this]
    {
        refreshSelectorAvailability();
        applyCurrentSelection();
    };
    depth.onChange = [this] { applyCurrentSelection(); };
    addAndMakeVisible(presence);
    addAndMakeVisible(depth);

    master.setSelectedId(processor.getSelectedMasterVolume() == 10 ? 2 : 1, juce::dontSendNotification);
    presence.setSelectedId(processor.getSelectedPresence() + 1, juce::dontSendNotification);
    depth.setSelectedId(processor.getSelectedDepth() + 1, juce::dontSendNotification);
    refreshSelectorAvailability();

    startTimerHz(4);
    timerCallback();
}

void SlamminMarshallAudioProcessorEditor::refreshSelectorAvailability()
{
    const int mv = master.getSelectedId() == 2 ? 10 : 5;
    const int p = std::max(0, presence.getSelectedId() - 1);

    for (int i = 0; i <= 9; ++i)
    {
        presence.setItemEnabled(i + 1, processor.hasPresence(mv, i));
        depth.setItemEnabled(i + 1, processor.hasDepth(mv, p, i));
    }

    if (!processor.hasPresence(mv, p))
    {
        for (int i = 0; i <= 9; ++i)
        {
            if (processor.hasPresence(mv, i))
            {
                presence.setSelectedId(i + 1, juce::dontSendNotification);
                break;
            }
        }
    }

    const int selectedP = std::max(0, presence.getSelectedId() - 1);
    if (!processor.hasDepth(mv, selectedP, std::max(0, depth.getSelectedId() - 1)))
    {
        for (int i = 0; i <= 9; ++i)
        {
            if (processor.hasDepth(mv, selectedP, i))
            {
                depth.setSelectedId(i + 1, juce::dontSendNotification);
                break;
            }
        }
    }
}

void SlamminMarshallAudioProcessorEditor::applyCurrentSelection()
{
    if (master.getSelectedId() == 0 || presence.getSelectedId() == 0 || depth.getSelectedId() == 0)
        return;

    const int mv = master.getSelectedId() == 2 ? 10 : 5;
    const int p = presence.getSelectedId() - 1;
    const int d = depth.getSelectedId() - 1;
    if (processor.isCaptureAvailable(mv, p, d))
        processor.setCaptureSelection(mv, p, d);
    timerCallback();
}

void SlamminMarshallAudioProcessorEditor::timerCallback()
{
    const int masterId = processor.getSelectedMasterVolume() == 10 ? 2 : 1;
    const int presenceId = processor.getSelectedPresence() + 1;
    const int depthId = processor.getSelectedDepth() + 1;

    if (master.getSelectedId() != masterId)
        master.setSelectedId(masterId, juce::dontSendNotification);
    if (presence.getSelectedId() != presenceId)
        presence.setSelectedId(presenceId, juce::dontSendNotification);
    if (depth.getSelectedId() != depthId)
        depth.setSelectedId(depthId, juce::dontSendNotification);

    refreshSelectorAvailability();

    status.setText(processor.getStatus(), juce::dontSendNotification);
    const auto name = processor.getSelectedFilename();
    filename.setText(name.isNotEmpty() ? "CURRENT CAPTURE: " + name : "CURRENT CAPTURE: NONE", juce::dontSendNotification);

    favouriteButton.setEnabled(name.isNotEmpty());
    favouriteButton.setButtonText(processor.isCurrentCaptureFavourite() ? "★ Favourited" : "☆ Favourite");
}

void SlamminMarshallAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff171717));
    g.setColour(juce::Colour(0xffd6d0c3));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(8.0f), 10.0f, 1.5f);
    g.setColour(juce::Colour(0xffb87333));
    g.drawLine(24.0f, 66.0f, static_cast<float>(getWidth()) - 24.0f, 66.0f, 2.0f);
    g.setColour(juce::Colours::white);
    g.setFont(13.0f);
    g.drawText("CAPTURE SELECTOR", 0, 76, getWidth(), 22, juce::Justification::centred);
    g.setColour(juce::Colour(0xff8a8a8a));
    g.drawText("Only combinations present in the selected folder are enabled.", 0, 105, getWidth(), 20,
               juce::Justification::centred);
}

void SlamminMarshallAudioProcessorEditor::resized()
{
    title.setBounds(24, 18, getWidth() - 48, 42);
    chooseFolder.setBounds(55, 132, 210, 32);
    rescan.setBounds(280, 132, 110, 32);
    favouriteButton.setBounds(410, 132, 135, 32);

    masterLabel.setBounds(70, 190, 145, 24);
    master.setBounds(250, 188, 250, 28);
    presenceLabel.setBounds(70, 240, 145, 24);
    presence.setBounds(250, 238, 250, 28);
    depthLabel.setBounds(70, 290, 145, 24);
    depth.setBounds(250, 288, 250, 28);

    filename.setBounds(20, 332, getWidth() - 40, 22);
    status.setBounds(20, 356, getWidth() - 40, 24);
}
