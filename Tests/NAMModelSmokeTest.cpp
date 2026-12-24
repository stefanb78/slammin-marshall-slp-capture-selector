#include "NAM/get_dsp.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <vector>

namespace fs = std::filesystem;

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        std::cerr << "Usage: NAMModelSmokeTest <capture-folder-or-file.nam>\n";
        return 2;
    }

    const fs::path suppliedPath = fs::u8path(argv[1]);
    std::vector<fs::path> files;

    try
    {
        if (fs::is_regular_file(suppliedPath))
            files.push_back(suppliedPath);
        else if (fs::is_directory(suppliedPath))
        {
            for (const auto& entry : fs::directory_iterator(suppliedPath))
            {
                if (entry.is_regular_file() && entry.path().extension() == ".nam")
                    files.push_back(entry.path());
            }
        }
        else
        {
            std::cerr << "Path does not exist or is not a regular file/directory: "
                      << suppliedPath.string() << "\n";
            return 2;
        }
    }
    catch (const std::exception& error)
    {
        std::cerr << "Cannot enumerate capture path: " << error.what() << "\n";
        return 2;
    }

    std::sort(files.begin(), files.end());
    if (files.empty())
    {
        std::cerr << "No .nam files found.\n";
        return 2;
    }

    constexpr int blockSize = 256;
    int passed = 0;
    int failed = 0;

    for (const auto& file : files)
    {
        try
        {
            auto model = nam::get_dsp(file, nam::DspLoadOptions { std::optional<bool> { false } });
            if (!model)
                throw std::runtime_error("NAM Core returned an empty model.");
            if (model->NumInputChannels() != 1 || model->NumOutputChannels() != 1)
                throw std::runtime_error("Expected a mono-in / mono-out model.");

            const double sampleRate = model->GetExpectedSampleRate() > 0.0
                ? model->GetExpectedSampleRate() : 48000.0;
            model->Reset(sampleRate, blockSize);
            model->prewarm();

            std::vector<NAM_SAMPLE> input(blockSize, NAM_SAMPLE {});
            std::vector<NAM_SAMPLE> output(blockSize, NAM_SAMPLE {});
            input[0] = static_cast<NAM_SAMPLE>(0.1);
            NAM_SAMPLE* inputChannels[1] { input.data() };
            NAM_SAMPLE* outputChannels[1] { output.data() };
            model->process(inputChannels, outputChannels, blockSize);

            const bool finite = std::all_of(output.begin(), output.end(), [](NAM_SAMPLE value)
            {
                return std::isfinite(static_cast<double>(value));
            });
            if (!finite)
                throw std::runtime_error("NAM render produced a non-finite sample.");

            ++passed;
            std::cout << "[PASS] " << file.filename().string()
                      << " | " << sampleRate << " Hz | "
                      << model->NumInputChannels() << " in / "
                      << model->NumOutputChannels() << " out\n";
        }
        catch (const std::exception& error)
        {
            ++failed;
            std::cerr << "[FAIL] " << file.filename().string() << " | " << error.what() << "\n";
        }
    }

    std::cout << "\nNAM smoke test: " << passed << " passed, " << failed << " failed, "
              << files.size() << " total.\n";
    return failed == 0 ? 0 : 1;
}
