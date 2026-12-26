#include "gokturk/runtime/validation/Validator.hpp"

#include <algorithm>
#include <cctype>
#include <iterator>
#include <system_error>

namespace Gokturk::Runtime
{
    namespace
    {
        [[nodiscard]]
        bool containsNullCharacter(const std::string& value) noexcept
        {
            return value.find('\0') != std::string::npos;
        }

        [[nodiscard]]
        bool isValidEnvironmentKey(const std::string& key) noexcept
        {
            return
                !key.empty() &&
                key.find('=') == std::string::npos &&
                !containsNullCharacter(key);
        }

        [[nodiscard]]
        bool isValidEnvironmentValue(const std::string& value) noexcept
        {
            return !containsNullCharacter(value);
        }

        [[nodiscard]]
        bool environmentKeysConflict(
            const std::string& left,
            const std::string& right) noexcept
        {
#ifdef _WIN32
            if (left.size() != right.size())
                return false;

            return std::equal(
                left.begin(),
                left.end(),
                right.begin(),
                [](unsigned char a, unsigned char b)
                {
                    return std::tolower(a) == std::tolower(b);
                }
            );
#else
            return left == right;
#endif
        }
    }

    std::optional<std::string> Validator::validate(
        const RuntimeRequest& request)
    {
        switch (request.language)
        {
            case Language::Python:
            case Language::CSharp:
            case Language::Cpp:
            case Language::Java:
                break;

            default:
                return "Unsupported or unknown language.";
        }

        if (request.sourceFile.empty())
            return "Source file path is empty.";

        std::error_code error;

        const bool sourceExists =
            std::filesystem::is_regular_file(request.sourceFile, error);

        if (error)
            return "Unable to inspect source file.";

        if (!sourceExists)
            return "Source file does not exist or is not a regular file.";

        if (request.timeout <= std::chrono::milliseconds::zero())
            return "Execution timeout must be greater than zero.";

        if (!request.workingDirectory.empty())
        {
            error.clear();

            const bool directoryExists =
                std::filesystem::is_directory(request.workingDirectory, error);

            if (error)
                return "Unable to inspect working directory.";

            if (!directoryExists)
                return "Working directory does not exist or is not a directory.";
        }

        for (const auto& argument : request.arguments)
        {
            if (containsNullCharacter(argument))
                return "Command-line argument contains a null character.";
        }

        for (auto iterator = request.environment.begin();
             iterator != request.environment.end();
             ++iterator)
        {
            const auto& [key, value] = *iterator;

            if (!isValidEnvironmentKey(key))
                return "Environment variable contains an invalid key.";

            if (!isValidEnvironmentValue(value))
                return "Environment variable value contains a null character.";

            for (auto other = std::next(iterator);
                 other != request.environment.end();
                 ++other)
            {
                if (environmentKeysConflict(key, other->first))
                    return "Environment variable keys conflict.";
            }
        }


        return std::nullopt;
    }
}


