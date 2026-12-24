#pragma once

// AudioDSPTools' pinned ResamplingContainer headers reference these two
// iPlug constants while their IPlugPlatform include is commented out.
// Keep only the required constants here; this project does not depend on
// or redistribute the iPlug2 framework itself.
namespace iplug
{
inline constexpr double PI = 3.1415926535897932384626433832795;
inline constexpr int DEFAULT_BLOCK_SIZE = 1024;
}

#ifndef DEFAULT_BLOCK_SIZE
namespace dsp
{
using iplug::DEFAULT_BLOCK_SIZE;
}
#endif
