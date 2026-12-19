#include "gokturk/runtime/toolchain/ToolchainVerifier.hpp"
#include "gokturk/runtime/process/ProcessRunner.hpp"

#include <regex>
#include <string>
#include <utility>

namespace Gokturk::Runtime
{
    namespace
    {
        [[nodiscard]]
        std::string extractVersion(const std::string& output)
        {
            static const std::regex versionPattern(
                R"((\d+(?:\.\d+){0,3}))"
            );

            std::smatch match;

            if (!std::regex_search(output, match, versionPattern))
                return {};

            return match.str(1);
        }
    }

    ToolchainVerifier::ToolchainVerifier(
        std::chrono::milliseconds timeout)
        : m_timeout(timeout)
    {
        if (m_timeout <= std::chrono::milliseconds::zero())
            m_timeout = std::chrono::seconds(5);
    }

    ToolchainVerificationResult ToolchainVerifier::verify(
        ToolchainDescriptor& toolchain) const
    {
        ToolchainVerificationResult result;

        toolchain.detectionStatus = DetectionStatus::VerificationFailed;
        toolchain.version.clear();
        toolchain.verificationMessage.clear();

        if (!toolchain.isValid())
        {
            result.message = "Invalid toolchain descriptor.";
            toolchain.verificationMessage = result.message;
            return result;
        }

        if (toolchain.versionArguments.empty())
        {
            result.message = "No version arguments configured.";
            toolchain.verificationMessage = result.message;
            return result;
        }

        Process::ProcessRunRequest request;
        request.executablePath = toolchain.executablePath;
        request.arguments = toolchain.versionArguments;
        request.timeout = m_timeout;
        request.maxOutputBytes = 64 * 1024;

        Process::ProcessRunner runner;
        const auto processResult = runner.run(request);

        if (!processResult)
        {
            result.message = processResult.error().message;
            toolchain.verificationMessage = result.message;
            return result;
        }

        result.standardOutput = processResult->standardOutput;
        result.standardError = processResult->standardError;
        result.executionTime = processResult->executionTime;

        if (processResult->exitCode != 0)
        {
            result.message =
                "Version command returned a non-zero exit code: " +
                std::to_string(processResult->exitCode);

            toolchain.verificationMessage = result.message;
            return result;
        }

        std::string combinedOutput = result.standardOutput;
        combinedOutput.push_back('\n');
        combinedOutput += result.standardError;

        result.version = extractVersion(combinedOutput);

        if (result.version.empty())
        {
            result.message = "Version information could not be parsed.";
            toolchain.verificationMessage = result.message;
            return result;
        }

        result.succeeded = true;
        result.message = "Toolchain version verified successfully.";

        toolchain.version = result.version;
        toolchain.detectionStatus = DetectionStatus::Verified;
        toolchain.verificationMessage = result.message;

        return result;
    }
}
