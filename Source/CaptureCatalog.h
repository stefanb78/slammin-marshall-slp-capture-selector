#pragma once

#include <array>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace slammin
{
struct CaptureId
{
    int masterVolumeFileToken = 5; // 5 or 9; UI displays 5 or 10.
    int presence = 0;
    int depth = 0;

    friend bool operator==(const CaptureId&, const CaptureId&) = default;
};

struct CaptureEntry
{
    CaptureId id;
    std::filesystem::path file;
};

class CaptureCatalog
{
public:
    // Scans only direct children of the selected folder. The returned list is
    // deterministic and contains only filenames matching the exact capture
    // naming convention.
    static std::vector<CaptureEntry> scan(const std::filesystem::path& folder);

    static bool isValidCombination(int masterVolumeUi, int presence, int depth);
    static std::string expectedFilename(const CaptureId& id);
    static int uiMasterVolume(const CaptureId& id);
};
}
