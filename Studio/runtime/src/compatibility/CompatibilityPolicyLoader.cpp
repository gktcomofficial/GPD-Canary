#include "gokturk/runtime/compatibility/CompatibilityPolicyLoader.hpp"

#include <nlohmann/json.hpp>

#include <charconv>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <fstream>
#include <string>
#include <system_error>
#include <utility>

namespace Gokturk::Runtime
{
    namespace
    {
        using Json = nlohmann::json;

        bool parseVersion(
            const std::string& value,
            Version& result
        )
        {
            Version parsed{};
            std::uint32_t* parts[] = {
                &parsed.major,
                &parsed.minor,
                &parsed.patch
            };

            std::size_t start = 0;

            for (std::size_t i = 0; i < 3; ++i)
            {
                const std::size_t end = value.find('.', start);

                if ((i < 2 && end == std::string::npos) ||
                    (i == 2 && end != std::string::npos))
                    return false;

                const std::size_t length =
                    (end == std::string::npos)
                    ? value.size() - start
                    : end - start;

                if (length == 0)
                    return false;

                const char* first = value.data() + start;
                const char* last = first + length;

                const auto conversion = std::from_chars(
                    first,
                    last,
                    *parts[i]
                );

                if (conversion.ec != std::errc{} ||
                    conversion.ptr != last)
                    return false;

                start = (end == std::string::npos)
                    ? value.size()
                    : end + 1;
            }

            result = parsed;
            return true;
        }

        bool parseStatus(
            const std::string& value,
            CompatibilityStatus& result
        )
        {
            if (value == "FullySupported")
                result = CompatibilityStatus::FullySupported;
            else if (value == "Compatible")
                result = CompatibilityStatus::Compatible;
            else if (value == "DetectionOnly")
                result = CompatibilityStatus::DetectionOnly;
            else if (value == "Deprecated")
                result = CompatibilityStatus::Deprecated;
            else if (value == "Unsupported")
                result = CompatibilityStatus::Unsupported;
            else if (value == "EndOfLife")
                result = CompatibilityStatus::EndOfLife;
            else
                return false;

            return true;
        }
    }

    std::optional<CompatibilityPolicy>
    CompatibilityPolicyLoader::loadFromFile(
        const std::filesystem::path& filePath,
        std::string* errorMessage
    ) const
    {
        const auto fail = [errorMessage](const std::string& message)
        {
            if (errorMessage)
                *errorMessage = message;

            return std::optional<CompatibilityPolicy>{};
        };

        try
        {
            std::ifstream file(filePath);

            if (!file.is_open())
                return fail("Unable to open policy file.");

            Json document;
            file >> document;

            if (!document.is_object())
                return fail("Policy root must be a JSON object.");

            if (!document.contains("technology") ||
                !document["technology"].is_string())
                return fail("Missing or invalid technology.");

            if (!document.contains("description") ||
                !document["description"].is_string())
                return fail("Missing or invalid description.");

            if (!document.contains("enabled") ||
                !document["enabled"].is_boolean())
                return fail("Missing or invalid enabled field.");

            if (!document.contains("versionRules") ||
                !document["versionRules"].is_array() ||
                document["versionRules"].empty())
                return fail("versionRules must be a non-empty array.");

            CompatibilityPolicy policy;

            policy.technology = document["technology"].get<std::string>();
            policy.description = document["description"].get<std::string>();
            policy.enabled = document["enabled"].get<bool>();

            if (policy.technology.empty())
                return fail("Technology cannot be empty.");

            for (const auto& item : document["versionRules"])
            {
                if (!item.is_object() ||
                    !item.contains("minimum") ||
                    !item.contains("maximum") ||
                    !item.contains("status"))
                    return fail("Invalid version rule structure.");

                if (!item["minimum"].is_string() ||
                    !item["maximum"].is_string() ||
                    !item["status"].is_string())
                    return fail("Invalid version rule field types.");

                VersionRule rule;

                Version minimum{};
                Version maximum{};

                if (!parseVersion(
                        item["minimum"].get<std::string>(),
                        minimum))
                    return fail("Invalid minimum version.");

                if (!parseVersion(
                        item["maximum"].get<std::string>(),
                        maximum))
                    return fail("Invalid maximum version.");

                if (minimum > maximum)
                    return fail("Minimum version exceeds maximum version.");

                rule.versions.minimum = minimum;
                rule.versions.maximum = maximum;
                rule.versions.hasMinimum = true;
                rule.versions.hasMaximum = true;

                if (!parseStatus(
                        item["status"].get<std::string>(),
                        rule.status))
                    return fail("Unknown compatibility status.");

                policy.versionRules.push_back(std::move(rule));
            }

            if (errorMessage)
                errorMessage->clear();

            return policy;
        }
        catch (const Json::exception& exception)
        {
            return fail(
                std::string("JSON error: ") + exception.what()
            );
        }
        catch (const std::exception& exception)
        {
            return fail(
                std::string("File or parsing error: ") + exception.what()
            );
        }
    }
}

