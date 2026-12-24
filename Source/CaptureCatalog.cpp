#include "CaptureCatalog.h"

#include <algorithm>
#include <array>
#include <regex>
#include <system_error>

namespace slammin
{
namespace
{
constexpr std::array<int, 4> commonDepths { 0, 3, 5, 8 };
constexpr std::array<int, 5> fullDepths { 0, 3, 5, 8, 9 };

bool inValues(int value, const auto& values)
{
    return std::find(values.begin(), values.end(), value) != values.end();
}
}

bool CaptureCatalog::isValidCombination(int masterVolumeUi, int presence, int depth)
{
    if (masterVolumeUi != 5 && masterVolumeUi != 10)
        return false;

    if (presence != 0 && presence != 3 && presence != 5 && presence != 8 && presence != 9)
        return false;

    const bool hasDepthNine = presence >= 5;
    return hasDepthNine ? inValues(depth, fullDepths) : inValues(depth, commonDepths);
}

std::string CaptureCatalog::expectedFilename(const CaptureId& id)
{
    return "SLAMMIN_MARSHALL_SLP_PA_MV" + std::to_string(id.masterVolumeFileToken)
        + "_P" + std::to_string(id.presence)
        + "_D" + std::to_string(id.depth) + "_S.nam";
}

int CaptureCatalog::uiMasterVolume(const CaptureId& id)
{
    return id.masterVolumeFileToken == 9 ? 10 : 5;
}

std::vector<CaptureEntry> CaptureCatalog::scan(const std::filesystem::path& folder)
{
    std::vector<CaptureEntry> result;
    std::error_code ec;
    if (!std::filesystem::is_directory(folder, ec) || ec)
        return result;

    static const std::regex pattern(
        R"(^SLAMMIN_MARSHALL_SLP_PA_MV([59])_P([0-9])_D([0-9])_S\.nam$)",
        std::regex::ECMAScript | std::regex::icase);

    std::filesystem::directory_iterator it(folder, std::filesystem::directory_options::skip_permission_denied, ec);
    const std::filesystem::directory_iterator end;
    for (; !ec && it != end; it.increment(ec))
    {
        std::error_code itemError;
        if (!it->is_regular_file(itemError) || itemError)
            continue;

        std::smatch match;
        const auto filename = it->path().filename().string();
        if (!std::regex_match(filename, match, pattern))
            continue;

        CaptureId id {
            std::stoi(match[1].str()),
            std::stoi(match[2].str()),
            std::stoi(match[3].str())
        };

        if (isValidCombination(uiMasterVolume(id), id.presence, id.depth))
            result.push_back({ id, it->path() });
    }

    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b)
    {
        if (a.id.masterVolumeFileToken != b.id.masterVolumeFileToken)
            return a.id.masterVolumeFileToken < b.id.masterVolumeFileToken;
        if (a.id.presence != b.id.presence)
            return a.id.presence < b.id.presence;
        return a.id.depth < b.id.depth;
    });

    result.erase(std::unique(result.begin(), result.end(), [](const auto& a, const auto& b)
    {
        return a.id == b.id;
    }), result.end());

    return result;
}
}
