#pragma once

#include "ToolchainRegistry.hpp"

#include <cstddef>
#include <vector>

namespace Gokturk::Runtime
{
    struct ToolchainDetectionResult
    {
        std::size_t discoveredCount{ 0 };
        std::size_t registeredCount{ 0 };
        std::size_t skippedCount{ 0 };
    };

    class ToolchainDetector
    {
    public:
        explicit ToolchainDetector(ToolchainRegistry& registry);

        [[nodiscard]]
        ToolchainDetectionResult detect();

    private:
        ToolchainRegistry& m_registry;
    };
}
