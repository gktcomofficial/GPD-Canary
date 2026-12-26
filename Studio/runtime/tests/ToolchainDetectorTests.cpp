#include "gokturk/runtime/toolchain/ToolchainDetector.hpp"

#include <cassert>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

using namespace Gokturk::Runtime;

int main()
{
    namespace fs = std::filesystem;

    const char* originalPath = std::getenv("PATH");
    const std::string previousPath =
        originalPath != nullptr ? originalPath : "";

    const auto temporaryDirectory =
        fs::temp_directory_path() /
        ("gpd-toolchain-tests-" +
         std::to_string(
             std::chrono::steady_clock::now()
                 .time_since_epoch().count()
         ));

    fs::create_directories(temporaryDirectory);

    {
        std::ofstream(temporaryDirectory / "python.exe").put(' ');
        std::ofstream(temporaryDirectory / "gcc.exe").put(' ');
        std::ofstream(temporaryDirectory / "java.exe").put(' ');
        std::ofstream(temporaryDirectory / "javac.exe").put(' ');
    }

    if (_putenv_s("PATH", temporaryDirectory.string().c_str()) != 0)
    {
        fs::remove_all(temporaryDirectory);
        return 1;
    }

    ToolchainRegistry registry;
    ToolchainDetector detector(registry);

    const auto firstResult = detector.detect();

    assert(firstResult.discoveredCount == 4);
    assert(firstResult.registeredCount == 4);
    assert(firstResult.skippedCount == 0);

    assert(registry.size() == 4);
    assert(registry.getToolchains(Language::Python).size() == 1);
    assert(registry.getToolchains(Language::Cpp).size() == 1);
    assert(registry.getToolchains(Language::Java).size() == 2);

    const auto secondResult = detector.detect();

    assert(secondResult.discoveredCount == 4);
    assert(secondResult.registeredCount == 0);
    assert(secondResult.skippedCount == 4);

    assert(registry.size() == 4);

    _putenv_s("PATH", previousPath.c_str());
    fs::remove_all(temporaryDirectory);

    std::cout << "ToolchainDetector tests passed.\n";

    return 0;
}
