#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <atomic>
#include <condition_variable>
#include <filesystem>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "CaptureCatalog.h"
#include "ResamplingNAM.h"

class SlamminMarshallAudioProcessor final : public juce::AudioProcessor,
                                            private juce::AsyncUpdater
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
    int getNumPrograms() override { return 46; }
    int getCurrentProgram() override { return currentProgram.load(std::memory_order_acquire); }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destinationData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    void chooseCaptureFolder();
    void rescanCaptures();
    bool isCaptureAvailable(int masterVolumeUi, int presence, int depth) const;
    bool hasPresence(int masterVolumeUi, int presence) const;
    bool hasDepth(int masterVolumeUi, int presence, int depth) const;
    void setCaptureSelection(int masterVolumeUi, int presence, int depth);
    bool toggleCurrentFavourite();
    bool isCurrentCaptureFavourite() const;
    std::vector<std::string> getFavouriteFilenames() const;

    const std::vector<slammin::CaptureEntry>& getCaptures() const noexcept { return captures; }
    juce::String getFolderPath() const { return captureFolder.getFullPathName(); }
    juce::String getStatus() const;
    juce::String getSelectedFilename() const;
    int getSelectedMasterVolume() const;
    int getSelectedPresence() const;
    int getSelectedDepth() const;

private:
    class RetiredModelQueue
    {
    public:
        static constexpr size_t capacity = 64;
        bool hasSpace() const noexcept;
        bool hasSpaceFor(size_t count) const noexcept;
        bool tryPush(nam::DSP* model) noexcept;
        bool tryPop(nam::DSP*& model) noexcept;
    private:
        std::array<nam::DSP*, capacity> slots {};
        std::atomic<size_t> writeIndex { 0 };
        std::atomic<size_t> readIndex { 0 };
    };

    void requestModelLoad(const std::filesystem::path& file, bool forceReload = false);
    void loaderLoop();
    void drainRetiredModels();
    void applyPendingModel() noexcept;
    void handleAsyncUpdate() override;
    void setStatus(const juce::String& newStatus);

    juce::File captureFolder;
    std::vector<slammin::CaptureEntry> captures;
    juce::AudioProcessorValueTreeState parameters;
    mutable std::mutex favouritesMutex;
    std::set<std::string> favouriteFilenames;

    mutable std::mutex statusMutex;
    juce::String status { "Choose the folder containing your 46 NAM captures" };
    juce::String selectedFilename;

    std::mutex requestMutex;
    std::condition_variable requestCondition;
    std::filesystem::path requestedFile;
    std::filesystem::path selectedFile;
    std::filesystem::path loadedFile;
    std::filesystem::path loadingFile;
    std::uint64_t requestSerial = 0;
    bool stopping = false;
    std::thread loaderThread;

    std::atomic<nam::DSP*> pendingModel { nullptr };
    RetiredModelQueue retiredModels;
    nam::DSP* activeModel = nullptr;       // Audio-thread owned.
    nam::DSP* transitionOldModel = nullptr; // Audio-thread owned during crossfade.
    int crossfadePosition = 0;
    int crossfadeLength = 0;

    std::atomic<double> requestedSampleRate { 48000.0 };
    std::atomic<int> requestedBlockSize { 512 };
    std::atomic<int> pendingLatency { 0 };
    std::atomic<int> pendingMidiProgram { -1 };
    std::atomic<bool> midiUpdateDispatchPending { false };
    std::atomic<int> currentProgram { 0 };
    std::atomic<bool> processingReady { false };
    std::atomic<bool> forceImmediateSwap { false };
    int preparedBlockSize = 512;
    std::vector<float> monoInput;
    std::vector<float> newModelOutput;
    std::vector<float> oldModelOutput;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SlamminMarshallAudioProcessor)
};
