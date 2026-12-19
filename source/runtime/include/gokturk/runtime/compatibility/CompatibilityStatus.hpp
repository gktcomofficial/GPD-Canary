#pragma once

#include <cstdint>

namespace Gokturk::Runtime
{
    enum class CompatibilityStatus : std::uint8_t
    {
        FullySupported = 0,
        Compatible,
        DetectionOnly,
        Deprecated,
        Unsupported,
        EndOfLife
    };
}
