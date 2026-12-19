#include "gokturk/runtime/compatibility/CompatibilityPolicyLoader.hpp"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

using namespace Gokturk::Runtime;

int main()
{
    CompatibilityPolicyLoader loader;

    const std::filesystem::path policyDirectory =
        std::filesystem::path(GOKTURK_SOURCE_DIR) /
        "source" / "runtime" / "compatibility" / "policies";

    const struct
    {
        const char* file;
        const char* expectedTechnology;
    } cases[] = {
        {"python.json", "Python"},
        {"dotnet.json", ".NET"},
        {"cpp.json", "C++"},
        {"java.json", "Java"}
    };

    for (const auto& test : cases)
    {
        std::string error;

        const auto policy = loader.loadFromFile(
            policyDirectory / test.file,
            &error
        );

        if (!policy)
        {
            std::cerr << "[FAIL] " << test.file
                      << ": " << error << '\n';
            return EXIT_FAILURE;
        }

        if (policy->technology != test.expectedTechnology)
        {
            std::cerr << "[FAIL] Unexpected technology in "
                      << test.file << '\n';
            return EXIT_FAILURE;
        }

        std::cout << "[PASS] " << test.file
                  << " loaded successfully.\n";
    }

    return EXIT_SUCCESS;
}
