#pragma once

#include "Version.hpp"

namespace Gokturk::Runtime
{
    struct VersionRange
    {
        Version minimum{};
        Version maximum{};

        bool hasMinimum{ false };
        bool hasMaximum{ false };

        [[nodiscard]]
        bool contains(const Version& version) const noexcept
        {
            if (hasMinimum && version < minimum)
                return false;

            if (hasMaximum && version > maximum)
                return false;

            return true;
        }
    };
}
