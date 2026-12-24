#pragma once

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <stdexcept>
#include <utility>

#include "NAM/dsp.h"
#include "NAM/slimmable.h"
#include "dsp/ResamplingContainer/ResamplingContainer.h"

// The upstream AudioDSPTools resampling container uses this default argument
// without depending directly on iPlug2's platform header.
#ifndef DEFAULT_BLOCK_SIZE
#define DEFAULT_BLOCK_SIZE 2048
#endif

class ResamplingNAM final : public nam::DSP
{
public:
    ResamplingNAM(std::unique_ptr<nam::DSP> model, double hostSampleRate, int maxBlockSize)
        : nam::DSP(model ? model->NumInputChannels() : 0,
                   model ? model->NumOutputChannels() : 0,
                   hostSampleRate),
          encapsulated(std::move(model)),
          encapsulatedSampleRate(encapsulated->GetExpectedSampleRate() > 0.0
                                     ? encapsulated->GetExpectedSampleRate()
                                     : 48000.0),
          supportsArbitraryRate(encapsulated->SupportsArbitrarySampleRate()),
          resampler(encapsulatedSampleRate),
          blockProcessor([this](NAM_SAMPLE** input, NAM_SAMPLE** output, int frames)
          {
              encapsulated->process(input, output, frames);
          })
    {
        if (!encapsulated || NumInputChannels() != 1 || NumOutputChannels() != 1)
            throw std::runtime_error("This capture set requires a mono-input, mono-output NAM model.");

        Reset(hostSampleRate, maxBlockSize);
    }

    void process(NAM_SAMPLE** input, NAM_SAMPLE** output, int frames) override
    {
        if (frames > GetMaxBufferSize())
            throw std::runtime_error("NAM process block exceeded the prepared maximum size.");

        if (needsResampling())
            resampler.ProcessBlock(input, output, frames, blockProcessor);
        else
            encapsulated->process(input, output, frames);
    }

    void Reset(double sampleRate, int maxBlockSize) override
    {
        if (sampleRate <= 0.0 || maxBlockSize <= 0)
            throw std::invalid_argument("Invalid host sample rate or block size.");

        mExpectedSampleRate = sampleRate;
        SetMaxBufferSize(maxBlockSize);

        if (needsResampling())
        {
            resampler.Reset(sampleRate, maxBlockSize);
            const int innerBlockSize = static_cast<int>(
                std::ceil(static_cast<double>(maxBlockSize) * encapsulatedSampleRate / sampleRate));
            encapsulated->Reset(encapsulatedSampleRate, std::max(1, innerBlockSize));
        }
        else
        {
            encapsulated->Reset(sampleRate, maxBlockSize);
        }
    }

    int GetLatency() const
    {
        return needsResampling() ? resampler.GetLatency() : 0;
    }

    nam::SlimmableModel* GetSlimmableModel()
    {
        return dynamic_cast<nam::SlimmableModel*>(encapsulated.get());
    }

private:
    bool needsResampling() const
    {
        return !supportsArbitraryRate && std::abs(GetExpectedSampleRate() - encapsulatedSampleRate) > 0.5;
    }

    std::unique_ptr<nam::DSP> encapsulated;
    const double encapsulatedSampleRate;
    const bool supportsArbitraryRate;
    dsp::ResamplingContainer<NAM_SAMPLE, 1, 12, 1> resampler;
    std::function<void(NAM_SAMPLE**, NAM_SAMPLE**, int)> blockProcessor;
};
