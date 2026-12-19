#pragma once

#include "../RuntimeRequest.hpp"
#include <optional>
#include <string>

namespace Gokturk::Runtime
{
    class Validator
    {
    public:
        [[nodiscard]]
        static std::optional<std::string> validate(
            const RuntimeRequest& request
        );
    };
}
