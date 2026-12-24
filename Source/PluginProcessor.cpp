#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
juce::AudioProcessorValueTreeState::ParameterLayout makeParameters()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back(std::make_unique<juce::AudioParameterFloat>("master", "Master Volume",
        juce::NormalisableRange<float>(5.0f, 10.0f, 5.0f), 5.0f));
    p.push_back(std::make_unique<juce::AudioParameterInt>("presence", "Presence", 0, 9, 0));
    p.push_back(std::make_unique<juce::AudioParameterInt>("depth", "Depth", 0, 9, 0));
    return { p.begin(), p.end() };
}
}

SlamminMarshallAudioProcessor::SlamminMarshallAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::mono(), true)
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::mono(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", makeParameters())
{
}

SlamminMarshallAudioProcessor::~SlamminMarshallAudioProcessor() = default;

void SlamminMarshallAudioProcessor::prepareToPlay(double, int) {}
void SlamminMarshallAudioProcessor::releaseResources() {}

bool SlamminMarshallAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();
    return input == output && (input == juce::AudioChannelSet::mono()
                               || input == juce::AudioChannelSet::stereo());
}

void SlamminMarshallAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused(midi);
    // Intentionally silent scaffold. Real NAM inference must be integrated
    // before this processor can be considered usable.
    buffer.clear();
}

juce::AudioProcessorEditor* SlamminMarshallAudioProcessor::createEditor()
{
    return new SlamminMarshallAudioProcessorEditor(*this);
}

void SlamminMarshallAudioProcessor::chooseCaptureFolder()
{
    auto chooser = std::make_shared<juce::FileChooser>(
        "Select folder containing the SLAMMIN' SLP .nam captures",
        captureFolder, "*.nam");

    chooser->launchAsync(juce::FileBrowserComponent::openMode
                         | juce::FileBrowserComponent::canSelectDirectories,
        [this, chooser](const juce::FileChooser& fc)
        {
            const auto selected = fc.getResult();
            if (selected.isDirectory())
            {
                captureFolder = selected;
                rescanCaptures();
            }
        });
}

void SlamminMarshallAudioProcessor::rescanCaptures()
{
    captures = slammin::CaptureCatalog::scan(captureFolder.getFullPathName().toStdString());
    status = juce::String(captures.size()) + " matching captures found; NAM inference not connected";
}

void SlamminMarshallAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    projectState.setProperty("captureFolder", captureFolder.getFullPathName(), nullptr);
    if (auto xml = projectState.createXml())
        copyXmlToBinary(*xml, dest);
}

void SlamminMarshallAudioProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
    {
        auto restored = juce::ValueTree::fromXml(*xml);
        if (restored.isValid())
        {
            projectState = restored;
            captureFolder = juce::File(projectState.getProperty("captureFolder").toString());
            rescanCaptures();
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SlamminMarshallAudioProcessor();
}
