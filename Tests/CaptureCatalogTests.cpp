#include "CaptureCatalog.h"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

int main()
{
    using namespace slammin;

    assert(CaptureCatalog::isValidCombination(5, 0, 0));
    assert(CaptureCatalog::isValidCombination(10, 9, 9));
    assert(!CaptureCatalog::isValidCombination(5, 0, 9));
    assert(!CaptureCatalog::isValidCombination(5, 1, 3));
    assert(!CaptureCatalog::isValidCombination(9, 5, 5));

    CaptureId mv9 { 9, 5, 9 };
    assert(CaptureCatalog::uiMasterVolume(mv9) == 10);
    assert(CaptureCatalog::expectedFilename(mv9)
           == "SLAMMIN_MARSHALL_SLP_PA_MV9_P5_D9_S.nam");

    const auto testFolder = std::filesystem::temp_directory_path() / "slammin_capture_catalog_test";
    std::error_code ec;
    std::filesystem::remove_all(testFolder, ec);
    std::filesystem::create_directories(testFolder);

    int expected = 0;
    for (int mv : { 5, 9 })
    {
        for (int p : { 0, 3, 5, 8, 9 })
        {
            for (int d = 0; d <= 9; ++d)
            {
                if (!CaptureCatalog::isValidCombination(mv == 9 ? 10 : 5, p, d))
                    continue;
                ++expected;
                std::ofstream(testFolder / CaptureCatalog::expectedFilename({ mv, p, d })).put('x');
            }
        }
    }

    // A plausible but unavailable combination and unrelated file are ignored.
    std::ofstream(testFolder / "SLAMMIN_MARSHALL_SLP_PA_MV5_P0_D9_S.nam").put('x');
    std::ofstream(testFolder / "not-a-capture.nam").put('x');

    const auto found = CaptureCatalog::scan(testFolder);
    assert(expected == 46);
    assert(found.size() == 46);

    std::filesystem::remove_all(testFolder, ec);
    std::cout << "CaptureCatalogTests passed: " << found.size() << " captures.\n";
    return 0;
}
