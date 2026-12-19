#pragma once

#include "CompatibilityPolicy.hpp"

#include <filesystem>
#include <optional>
#include <string>

namespace Gokturk::Runtime
{
    class CompatibilityPolicyLoader
    {
    public:
        [[nodiscard]]
        std::optional<CompatibilityPolicy> loadFromFile(
            const std::filesystem::path& filePath,
            std::string* errorMessage = nullptr
        ) const;
    };
}
