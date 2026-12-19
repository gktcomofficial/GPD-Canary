#pragma once

#include <compare>
#include <cstdint>

namespace Gokturk::Runtime
{
    struct Version
    {
        std::uint32_t major{ 0 };
        std::uint32_t minor{ 0 };
        std::uint32_t patch{ 0 };

        [[nodiscard]]
        auto operator<=>(const Version&) const noexcept = default;
    };
}
