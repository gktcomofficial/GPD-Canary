#pragma once

#include <string>

namespace Gokturk
{
    class Core
    {
    public:
        Core() = default;

        [[nodiscard]] std::string name() const;
        [[nodiscard]] std::string version() const;
    };
}
