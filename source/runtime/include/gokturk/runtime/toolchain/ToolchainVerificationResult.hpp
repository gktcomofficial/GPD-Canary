#pragma once

#include <chrono>
#include <string>

namespace Gokturk::Runtime
{
    struct ToolchainVerificationResult
    {
        bool succeeded{ false };

        std::string version;
        std::string message;
        std::string standardOutput;
        std::string standardError;

        std::chrono::milliseconds executionTime{ 0 };
    };
}
