#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "NAM/get_dsp.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <exception>

namespace
{
juce::AudioProcessorValueTreeState::ParameterLayout makeParameters()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> parameters;
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(
        "master", "Master Volume", juce::NormalisableRange<float>(5.0f, 10.0f, 5.0f), 5.0f));
    parameters.push_back(std::make_unique<juce::AudioParameterInt>("presence", "Presence", 0, 9, 0));
    parameters.push_back(std::make_unique<juce::AudioParameterInt>("depth", "Depth", 0, 9, 0));
    return { parameters.begin(), parameters.end() };
}
}

bool SlamminMarshallAudioProcessor::RetiredModelQueue::hasSpace() const noexcept
{
    const auto write = writeIndex.load(std::memory_order_relaxed);
    const auto next = (write + 1) % capacity;
    return next != readIndex.load(std::memory_order_acquire);
}

bool SlamminMarshallAudioProcessor::RetiredModelQueue::hasSpaceFor(size_t count) const noexcept
{
    const auto write = writeIndex.load(std::memory_order_relaxed);
    const auto read = readIndex.load(std::memory_order_acquire);
    const auto used = (write + capacity - read) % capacity;
    return count <= (capacity - 1 - used);
}

bool SlamminMarshallAudioProcessor::RetiredModelQueue::tryPush(nam::DSP* model) noexcept
{
    const auto write = writeIndex.load(std::memory_order_relaxed);
    const auto next = (write + 1) % capacity;
    if (next == readIndex.load(std::memory_order_acquire))
        return false;

    slots[write] = model;
    writeIndex.store(next, std::memory_order_release);
    return true;
}

bool SlamminMarshallAudioProcessor::RetiredModelQueue::tryPop(nam::DSP*& model) noexcept
{
    const auto read = readIndex.load(std::memory_order_relaxed);
    if (read == writeIndex.load(std::memory_order_acquire))
        return false;

    model = slots[read];
    slots[read] = nullptr;
    readIndex.store((read + 1) % capacity, std::memory_order_release);
    return true;
}

SlamminMarshallAudioProcessor::SlamminMarshallAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", makeParameters())
{
    loaderThread = std::thread([this] { loaderLoop(); });
}

SlamminMarshallAudioProcessor::~SlamminMarshallAudioProcessor()
{
    cancelPendingUpdate();
    {
        std::lock_guard<std::mutex> lock(requestMutex);
        stopping = true;
    }
    requestCondition.notify_one();
    if (loaderThread.joinable())
        loaderThread.join();

    delete pendingModel.exchange(nullptr, std::memory_order_acq_rel);
    delete activeModel;
    delete transitionOldModel;

    nam::DSP* retired = nullptr;
    while (retiredModels.tryPop(retired))
        delete retired;
}

void SlamminMarshallAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const int requestedSize = std::max(1, samplesPerBlock);
    const double previousRate = requestedSampleRate.exchange(sampleRate, std::memory_order_acq_rel);
    const int previousBlock = requestedBlockSize.exchange(requestedSize, std::memory_order_acq_rel);
    const bool formatChanged = std::abs(previousRate - sampleRate) > 0.5 || previousBlock != requestedSize;

    preparedBlockSize = requestedSize;
    monoInput.assign(static_cast<size_t>(preparedBlockSize), 0.0f);
    newModelOutput.assign(static_cast<size_t>(preparedBlockSize), 0.0f);
    oldModelOutput.assign(static_cast<size_t>(preparedBlockSize), 0.0f);

    if (formatChanged)
    {
        delete pendingModel.exchange(nullptr, std::memory_order_acq_rel);
        processingReady.store(false, std::memory_order_release);
        forceImmediateSwap.store(activeModel != nullptr, std::memory_order_release);
    }
    else if (activeModel != nullptr)
        processingReady.store(true, std::memory_order_release);

    std::filesystem::path currentFile;
    {
        std::lock_guard<std::mutex> lock(requestMutex);
        currentFile = selectedFile;
    }
    if (!currentFile.empty())
    {
        setStatus("Preparing capture for " + juce::String(sampleRate, 0) + " Hz...");
        requestModelLoad(currentFile, true);
    }
}
void SlamminMarshallAudioProcessor::releaseResources()
{
}

bool SlamminMarshallAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();
    return input == output &&
           (input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo());
}

void SlamminMarshallAudioProcessor::applyPendingModel() noexcept
{
    const bool immediateSwap = forceImmediateSwap.load(std::memory_order_acquire);
    if (transitionOldModel != nullptr && !immediateSwap)
        return;

    auto* candidate = pendingModel.load(std::memory_order_acquire);
    if (candidate == nullptr)
        return;

    const size_t retiredSlotsNeeded = immediateSwap
        ? static_cast<size_t>(activeModel != nullptr) + static_cast<size_t>(transitionOldModel != nullptr)
        : static_cast<size_t>(activeModel != nullptr);
    if (!retiredModels.hasSpaceFor(retiredSlotsNeeded))
        return;

    if (!pendingModel.compare_exchange_strong(candidate, nullptr,
                                               std::memory_order_acq_rel,
                                               std::memory_order_acquire))
        return;

    if (immediateSwap)
    {
        if (transitionOldModel != nullptr)
        {
            retiredModels.tryPush(transitionOldModel);
            transitionOldModel = nullptr;
        }
        if (activeModel != nullptr)
        {
            retiredModels.tryPush(activeModel);
            activeModel = nullptr;
        }
        activeModel = candidate;
        crossfadePosition = 0;
        crossfadeLength = 0;
        forceImmediateSwap.store(false, std::memory_order_release);
        processingReady.store(true, std::memory_order_release);
    }
    else if (activeModel != nullptr)
    {
        transitionOldModel = activeModel;
        activeModel = candidate;
        crossfadePosition = 0;
        const auto sr = requestedSampleRate.load(std::memory_order_acquire);
        crossfadeLength = std::max(1, static_cast<int>(std::round(sr * 0.035)));
        processingReady.store(true, std::memory_order_release);
    }
    else
    {
        activeModel = candidate;
        crossfadePosition = 0;
        crossfadeLength = 0;
        processingReady.store(true, std::memory_order_release);
    }

    if (auto* adapter = dynamic_cast<ResamplingNAM*>(candidate))
        pendingLatency.store(adapter->GetLatency(), std::memory_order_release);
}

void SlamminMarshallAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    for (const auto metadata : midi)
    {
        const auto message = metadata.getMessage();
        if (message.isProgramChange())
        {
            pendingMidiProgram.store(message.getProgramChangeNumber(), std::memory_order_release);
            midiUpdateDispatchPending.store(true, std::memory_order_release);
        }
    }

    applyPendingModel();

    const int inputChannels = getTotalNumInputChannels();
    const int outputChannels = getTotalNumOutputChannels();
    const int totalSamples = buffer.getNumSamples();

    if (!processingReady.load(std::memory_order_acquire))
    {
        for (int channel = 0; channel < outputChannels; ++channel)
        {
            if (channel < inputChannels)
                buffer.copyFrom(channel, 0, buffer, channel, 0, totalSamples);
            else if (inputChannels == 1)
                buffer.copyFrom(channel, 0, buffer, 0, 0, totalSamples);
            else
                buffer.clear(channel, 0, totalSamples);
        }
        return;
    }

    for (int start = 0; start < totalSamples; start += preparedBlockSize)
    {
        const int frames = std::min(preparedBlockSize, totalSamples - start);
        auto* monoIn = monoInput.data();
        auto* newOut = newModelOutput.data();
        auto* oldOut = oldModelOutput.data();

        const float* inLeft = inputChannels > 0 ? buffer.getReadPointer(0, start) : nullptr;
        const float* inRight = inputChannels > 1 ? buffer.getReadPointer(1, start) : nullptr;

        if (inputChannels > 1 && inRight != nullptr)
        {
            for (int i = 0; i < frames; ++i)
                monoIn[i] = 0.5f * (inLeft[i] + inRight[i]);
        }
        else if (inLeft != nullptr)
        {
            std::copy_n(inLeft, frames, monoIn);
        }
        else
        {
            std::fill_n(monoIn, frames, 0.0f);
        }

        if (activeModel != nullptr)
        {
            NAM_SAMPLE* inputPointers[1] { monoIn };
            NAM_SAMPLE* newOutputPointers[1] { newOut };
            activeModel->process(inputPointers, newOutputPointers, frames);

            bool doingCrossfade = transitionOldModel != nullptr && crossfadeLength > 0;
            if (doingCrossfade)
            {
                NAM_SAMPLE* oldOutputPointers[1] { oldOut };
                transitionOldModel->process(inputPointers, oldOutputPointers, frames);
            }

            for (int i = 0; i < frames; ++i)
            {
                float sample = newOut[i];
                if (doingCrossfade && crossfadePosition < crossfadeLength)
                {
                    const float amount = std::clamp(
                        static_cast<float>(crossfadePosition) / static_cast<float>(crossfadeLength), 0.0f, 1.0f);
                    sample = oldOut[i] * (1.0f - amount) + newOut[i] * amount;
                    ++crossfadePosition;
                }

                for (int channel = 0; channel < outputChannels; ++channel)
                    buffer.setSample(channel, start + i, sample);
            }

            if (transitionOldModel != nullptr && crossfadePosition >= crossfadeLength)
            {
                // Capacity was checked before the transition began; the single
                // consumer can only make more space while this fade is active.
                if (retiredModels.tryPush(transitionOldModel))
                    transitionOldModel = nullptr;
            }
        }
        else
        {
            // Until a capture is loaded, the plug-in is a transparent pass-through.
            for (int channel = 0; channel < outputChannels; ++channel)
            {
                if (channel < inputChannels)
                    buffer.copyFrom(channel, start, buffer, channel, start, frames);
                else if (inputChannels == 1)
                    buffer.copyFrom(channel, start, buffer, 0, start, frames);
                else
                    buffer.clear(channel, start, frames);
            }
        }
    }
}

juce::AudioProcessorEditor* SlamminMarshallAudioProcessor::createEditor()
{
    return new SlamminMarshallAudioProcessorEditor(*this);
}

void SlamminMarshallAudioProcessor::setStatus(const juce::String& newStatus)
{
    std::lock_guard<std::mutex> lock(statusMutex);
    status = newStatus;
}

juce::String SlamminMarshallAudioProcessor::getStatus() const
{
    std::lock_guard<std::mutex> lock(statusMutex);
    return status;
}

juce::String SlamminMarshallAudioProcessor::getSelectedFilename() const
{
    std::lock_guard<std::mutex> lock(statusMutex);
    return selectedFilename;
}

int SlamminMarshallAudioProcessor::getSelectedMasterVolume() const
{
    return static_cast<int>(std::lround(parameters.getRawParameterValue("master")->load()));
}

int SlamminMarshallAudioProcessor::getSelectedPresence() const
{
    return static_cast<int>(std::lround(parameters.getRawParameterValue("presence")->load()));
}

int SlamminMarshallAudioProcessor::getSelectedDepth() const
{
    return static_cast<int>(std::lround(parameters.getRawParameterValue("depth")->load()));
}

void SlamminMarshallAudioProcessor::setCurrentProgram(int index)
{
    if (index < 0 || index >= static_cast<int>(captures.size()))
        return;
    const auto& capture = captures[static_cast<size_t>(index)];
    currentProgram.store(index, std::memory_order_release);
    setCaptureSelection(slammin::CaptureCatalog::uiMasterVolume(capture.id),
                        capture.id.presence, capture.id.depth);
}

const juce::String SlamminMarshallAudioProcessor::getProgramName(int index)
{
    if (index < 0 || index >= static_cast<int>(captures.size()))
        return "Unavailable";
    const auto& id = captures[static_cast<size_t>(index)].id;
    return "MV" + juce::String(slammin::CaptureCatalog::uiMasterVolume(id))
        + "  P" + juce::String(id.presence) + "  D" + juce::String(id.depth);
}

bool SlamminMarshallAudioProcessor::isCaptureAvailable(int masterVolumeUi, int presence, int depth) const
{
    if (!slammin::CaptureCatalog::isValidCombination(masterVolumeUi, presence, depth))
        return false;

    const int token = masterVolumeUi == 10 ? 9 : 5;
    return std::any_of(captures.begin(), captures.end(), [&](const auto& capture)
    {
        return capture.id.masterVolumeFileToken == token &&
               capture.id.presence == presence &&
               capture.id.depth == depth;
    });
}

bool SlamminMarshallAudioProcessor::hasPresence(int masterVolumeUi, int presence) const
{
    const int token = masterVolumeUi == 10 ? 9 : 5;
    return std::any_of(captures.begin(), captures.end(), [&](const auto& capture)
    {
        return capture.id.masterVolumeFileToken == token && capture.id.presence == presence;
    });
}

bool SlamminMarshallAudioProcessor::hasDepth(int masterVolumeUi, int presence, int depth) const
{
    return isCaptureAvailable(masterVolumeUi, presence, depth);
}

void SlamminMarshallAudioProcessor::setCaptureSelection(int masterVolumeUi, int presence, int depth)
{
    if (!slammin::CaptureCatalog::isValidCombination(masterVolumeUi, presence, depth))
    {
        setStatus("That Presence / Depth combination is not part of the supplied capture set.");
        return;
    }

    auto setParameter = [this](const juce::String& id, float value)
    {
        if (auto* parameter = parameters.getParameter(id))
            parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
    };
    setParameter("master", static_cast<float>(masterVolumeUi));
    setParameter("presence", static_cast<float>(presence));
    setParameter("depth", static_cast<float>(depth));

    if (!isCaptureAvailable(masterVolumeUi, presence, depth))
    {
        setStatus("Capture not found in the selected folder; no substitute was loaded.");
        return;
    }

    const int token = masterVolumeUi == 10 ? 9 : 5;
    const auto it = std::find_if(captures.begin(), captures.end(), [&](const auto& capture)
    {
        return capture.id.masterVolumeFileToken == token &&
               capture.id.presence == presence &&
               capture.id.depth == depth;
    });

    if (it != captures.end())
    {
        currentProgram.store(static_cast<int>(std::distance(captures.begin(), it)), std::memory_order_release);
        requestModelLoad(it->file);
    }
}

bool SlamminMarshallAudioProcessor::toggleCurrentFavourite()
{
    const auto filename = getSelectedFilename().toStdString();
    if (filename.empty())
        return false;

    std::lock_guard<std::mutex> lock(favouritesMutex);
    const auto it = favouriteFilenames.find(filename);
    if (it != favouriteFilenames.end())
    {
        favouriteFilenames.erase(it);
        return false;
    }

    favouriteFilenames.insert(filename);
    return true;
}

bool SlamminMarshallAudioProcessor::isCurrentCaptureFavourite() const
{
    const auto filename = getSelectedFilename().toStdString();
    if (filename.empty())
        return false;

    std::lock_guard<std::mutex> lock(favouritesMutex);
    return favouriteFilenames.find(filename) != favouriteFilenames.end();
}

std::vector<std::string> SlamminMarshallAudioProcessor::getFavouriteFilenames() const
{
    std::lock_guard<std::mutex> lock(favouritesMutex);
    return { favouriteFilenames.begin(), favouriteFilenames.end() };
}

void SlamminMarshallAudioProcessor::requestModelLoad(
    const std::filesystem::path& file, bool forceReload)
{
    if (file.empty())
        return;

    nam::DSP* stalePending = nullptr;
    {
        std::lock_guard<std::mutex> lock(requestMutex);
        if (!forceReload && selectedFile == file &&
            (loadingFile == file || loadedFile == file))
            return;

        if (selectedFile != file || forceReload)
            loadedFile.clear();

        requestedFile = file;
        selectedFile = file;
        loadingFile = file;
        ++requestSerial;

        // The model has not been claimed by the audio thread if it is still in
        // pendingModel. Removing it here prevents a previous choice from being
        // applied after a newer request.
        stalePending = pendingModel.exchange(nullptr, std::memory_order_acq_rel);
    }

    delete stalePending;
    setStatus("Loading " + juce::String(file.filename().string()) + "...");
    requestCondition.notify_one();
}

void SlamminMarshallAudioProcessor::drainRetiredModels()
{
    nam::DSP* retired = nullptr;
    while (retiredModels.tryPop(retired))
        delete retired;
}

void SlamminMarshallAudioProcessor::loaderLoop()
{
    std::uint64_t handledSerial = 0;

    for (;;)
    {
        std::filesystem::path fileToLoad;
        std::uint64_t serial = 0;
        {
            std::unique_lock<std::mutex> lock(requestMutex);
            requestCondition.wait_for(lock, std::chrono::milliseconds(8), [&]
            {
                return stopping || requestSerial != handledSerial;
            });

            if (stopping)
                break;

            if (requestSerial != handledSerial)
            {
                fileToLoad = requestedFile;
                serial = requestSerial;
                handledSerial = serial;
            }
        }

        drainRetiredModels();

        // Poll the audio-thread MIDI flag from this non-real-time worker. The
        // audio callback never posts a JUCE message or acquires a mutex.
        if (midiUpdateDispatchPending.exchange(false, std::memory_order_acq_rel))
            triggerAsyncUpdate();

        if (fileToLoad.empty())
            continue;

        try
        {
            auto loaded = nam::get_dsp(fileToLoad, nam::DspLoadOptions { std::optional<bool> { false } });
            if (!loaded || loaded->NumInputChannels() != 1 || loaded->NumOutputChannels() != 1)
                throw std::runtime_error("The selected capture is not a mono-input, mono-output NAM model.");

            auto prepared = std::make_unique<ResamplingNAM>(
                std::move(loaded),
                requestedSampleRate.load(std::memory_order_acquire),
                requestedBlockSize.load(std::memory_order_acquire));

            const int latency = prepared->GetLatency();
            nam::DSP* displaced = nullptr;
            {
                std::lock_guard<std::mutex> lock(requestMutex);
                if (serial != requestSerial)
                    continue; // The newer request owns the pending slot.

                loadedFile = fileToLoad;
                loadingFile.clear();
                displaced = pendingModel.exchange(prepared.release(), std::memory_order_acq_rel);
            }
            delete displaced;

            pendingLatency.store(latency, std::memory_order_release);
            triggerAsyncUpdate();

            {
                std::lock_guard<std::mutex> lock(statusMutex);
                selectedFilename = juce::String(fileToLoad.filename().string());
                status = "Loaded " + selectedFilename;
            }
        }
        catch (const std::exception& error)
        {
            bool isCurrentRequest = false;
            {
                std::lock_guard<std::mutex> lock(requestMutex);
                if (serial == requestSerial)
                {
                    loadingFile.clear();
                    isCurrentRequest = true;
                }
            }
            if (isCurrentRequest)
                setStatus("NAM load failed: " + juce::String(error.what()));
        }
    }

    drainRetiredModels();
}

void SlamminMarshallAudioProcessor::handleAsyncUpdate()
{
    const int program = pendingMidiProgram.exchange(-1, std::memory_order_acq_rel);
    if (program >= 0)
        setCurrentProgram(program);
    setLatencySamples(pendingLatency.exchange(0, std::memory_order_acq_rel));
}

void SlamminMarshallAudioProcessor::chooseCaptureFolder()
{
    auto chooser = std::make_shared<juce::FileChooser>(
        "Select the folder containing the SLAMMIN' MARSHALL SLP .nam captures",
        captureFolder, "*.nam");

    chooser->launchAsync(juce::FileBrowserComponent::openMode
                         | juce::FileBrowserComponent::canSelectDirectories,
        [this, chooser](const juce::FileChooser& fileChooser)
        {
            const auto selected = fileChooser.getResult();
            if (!selected.isDirectory())
                return;

            captureFolder = selected;
            rescanCaptures();
        });
}

void SlamminMarshallAudioProcessor::rescanCaptures()
{
    captures = slammin::CaptureCatalog::scan(captureFolder.getFullPathName().toStdString());
    if (captures.empty())
    {
        setStatus("No matching SLAMMIN' SLP captures found in the selected folder.");
        return;
    }

    const int master = getSelectedMasterVolume();
    const int presence = getSelectedPresence();
    const int depth = getSelectedDepth();
    if (isCaptureAvailable(master, presence, depth))
    {
        const int token = master == 10 ? 9 : 5;
        const auto it = std::find_if(captures.begin(), captures.end(), [&](const auto& entry)
        {
            return entry.id.masterVolumeFileToken == token &&
                   entry.id.presence == presence &&
                   entry.id.depth == depth;
        });
        if (it != captures.end())
        {
            requestModelLoad(it->file);
            return;
        }
    }

    const auto& first = captures.front();
    setCaptureSelection(slammin::CaptureCatalog::uiMasterVolume(first.id),
                        first.id.presence, first.id.depth);
}

void SlamminMarshallAudioProcessor::getStateInformation(juce::MemoryBlock& destinationData)
{
    auto state = parameters.copyState();
    state.setProperty("captureFolder", captureFolder.getFullPathName(), nullptr);
    state.setProperty("masterVolume", getSelectedMasterVolume(), nullptr);
    state.setProperty("presence", getSelectedPresence(), nullptr);
    state.setProperty("depth", getSelectedDepth(), nullptr);

    juce::StringArray favourites;
    {
        std::lock_guard<std::mutex> lock(favouritesMutex);
        for (const auto& filename : favouriteFilenames)
            favourites.add(juce::String(filename));
    }
    state.setProperty("favouriteFilenames", favourites.joinIntoString("\n"), nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destinationData);
}

void SlamminMarshallAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        auto state = juce::ValueTree::fromXml(*xml);
        if (state.isValid())
        {
            parameters.replaceState(state);
            captureFolder = juce::File(state.getProperty("captureFolder").toString());

            juce::StringArray favourites;
            favourites.addLines(state.getProperty("favouriteFilenames").toString());
            {
                std::lock_guard<std::mutex> lock(favouritesMutex);
                favouriteFilenames.clear();
                for (const auto& filename : favourites)
                {
                    const auto trimmed = filename.trim();
                    if (trimmed.isNotEmpty())
                        favouriteFilenames.insert(trimmed.toStdString());
                }
            }

            rescanCaptures();
            const int master = static_cast<int>(state.getProperty("masterVolume", 5));
            const int presence = static_cast<int>(state.getProperty("presence", 0));
            const int depth = static_cast<int>(state.getProperty("depth", 0));
            if (isCaptureAvailable(master, presence, depth))
                setCaptureSelection(master, presence, depth);
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SlamminMarshallAudioProcessor();
}
