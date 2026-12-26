#pragma once

#include "RuntimeError.hpp"

#include <chrono>
#include <cstdint>
#include <string>

namespace Gokturk::Runtime
{
    struct RuntimeResult
    {
        bool succeeded{ false };
        bool timedOut{ false };
        bool cancelled{ false };

        std::int32_t exitCode{ -1 };

        std::string standardOutput;
        std::string standardError;

        std::chrono::milliseconds executionTime{ 0 };

        RuntimeError error;
    };
}
