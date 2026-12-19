#pragma once

#include "gokturk/runtime/RuntimeLanguage.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace Gokturk::Runtime
{
    enum class ToolchainKind
    {
        Interpreter,
        Compiler,
        Sdk,
        BuildTool
    };

    enum class DetectionStatus
    {
        Discovered,
        Verified,
        VerificationFailed
    };

    struct ToolchainDescriptor
    {
        Language language{ Language::Unknown };
        ToolchainKind kind{ ToolchainKind::Interpreter };
        DetectionStatus detectionStatus{ DetectionStatus::Discovered };

        std::string id;
        std::string displayName;
        std::string version;
        std::string verificationMessage;

        std::filesystem::path executablePath;

        std::vector<std::string> versionArguments;
        std::vector<std::string> defaultArguments;

        [[nodiscard]]
        bool isValid() const noexcept
        {
            const bool hasValidLanguage =
                language != Language::Unknown ||
                kind == ToolchainKind::BuildTool;

            return hasValidLanguage &&
                   !id.empty() &&
                   !executablePath.empty();
        }

        [[nodiscard]]
        bool isVerified() const noexcept
        {
            return detectionStatus == DetectionStatus::Verified;
        }
    };
}