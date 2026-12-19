#pragma once

#include "RuntimeLanguage.hpp"

#include <chrono>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace Gokturk::Runtime
{
    struct RuntimeRequest
    {
        Language language{ Language::Unknown };

        std::filesystem::path sourceFile;
        std::filesystem::path workingDirectory;

        std::vector<std::string> arguments;

        std::map<std::string, std::string> environment;

        std::string standardInput;

        std::chrono::milliseconds timeout{ 30000 };

        bool captureOutput{ true };
    };
}
