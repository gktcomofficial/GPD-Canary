#pragma once

#include <cstdint>

namespace Gokturk::Runtime
{
    enum class Language : std::uint8_t
    {
        Unknown = 0,
        Python,
        CSharp,
        Cpp,
        Java
    };
}