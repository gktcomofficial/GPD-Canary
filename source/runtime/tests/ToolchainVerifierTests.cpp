#include "gokturk/runtime/toolchain/ToolchainVerifier.hpp"

#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <iostream>

using namespace Gokturk::Runtime;

int main()
{
    namespace fs = std::filesystem;

    ToolchainVerifier verifier;

    ToolchainDescriptor invalid;
    const auto invalidResult = verifier.verify(invalid);

    assert(!invalidResult.succeeded);
    assert(invalid.detectionStatus == DetectionStatus::VerificationFailed);

    ToolchainDescriptor missing;
    missing.language = Language::Java;
    missing.kind = ToolchainKind::Compiler;
    missing.id = "missing-javac";
    missing.displayName = "Missing Java Compiler";
    missing.executablePath = "Z:\\missing\\javac.exe";
    missing.versionArguments = { "-version" };

    const auto missingResult = verifier.verify(missing);

    assert(!missingResult.succeeded);
    assert(missing.detectionStatus == DetectionStatus::VerificationFailed);

    const char* systemRoot = std::getenv("SystemRoot");

    if (systemRoot != nullptr)
    {
        const fs::path commandProcessor =
            fs::path(systemRoot) / "System32" / "cmd.exe";

        if (fs::is_regular_file(commandProcessor))
        {
            ToolchainDescriptor testToolchain;
            testToolchain.language = Language::Java;
            testToolchain.kind = ToolchainKind::Compiler;
            testToolchain.id = "verifier-test";
            testToolchain.displayName = "Verifier Test";
            testToolchain.executablePath = commandProcessor;
            testToolchain.versionArguments = {
                "/C",
                "echo",
                "javac 25.0.5.1"
            };

            const auto result = verifier.verify(testToolchain);

            assert(result.succeeded);
            assert(result.version == "25.0.5.1");
            assert(testToolchain.version == "25.0.5.1");
            assert(testToolchain.isVerified());
            assert(!result.standardOutput.empty());
        }
    }

    std::cout << "ToolchainVerifier tests passed.\n";
    return 0;
}
