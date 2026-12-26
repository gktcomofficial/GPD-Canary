#pragma once

#include "CompatibilityStatus.hpp"
#include "VersionRange.hpp"

#include <string>
#include <vector>

namespace Gokturk::Runtime
{
    struct VersionRule
    {
        VersionRange versions;

        CompatibilityStatus status{
            CompatibilityStatus::DetectionOnly
        };
    };

    struct CompatibilityPolicy
    {
        std::string technology;
        std::string description;

        std::vector<VersionRule> versionRules;

        bool enabled{ true };
    };
}
