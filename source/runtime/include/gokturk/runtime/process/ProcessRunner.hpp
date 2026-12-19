#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <string>
#include <vector>

namespace Gokturk::Runtime::Process
{
    enum class ProcessRunErrorCode
    {
        None = 0,
        InvalidRequest,
        StartFailed,
        WaitFailed,
        ReadFailed,
        Timeout,
        OutputLimitExceeded,
        JobTerminationFailed,
        InternalError
    };

    struct ProcessRunError
    {
        ProcessRunErrorCode code{ ProcessRunErrorCode::None };
        std::string message;
    };

    struct ProcessRunRequest
    {
        std::filesystem::path executablePath;
        std::vector<std::string> arguments;
        std::filesystem::path workingDirectory;

        std::chrono::milliseconds timeout{
            std::chrono::seconds(5)
        };

        std::size_t maxOutputBytes{ 1024 * 1024 };
    };

    struct ProcessRunResult
    {
        std::int32_t exitCode{ -1 };

        std::string standardOutput;
        std::string standardError;

        std::chrono::milliseconds executionTime{ 0 };
    };

    class ProcessRunner
    {
    public:
        ProcessRunner() = default;

        [[nodiscard]]
        std::expected<ProcessRunResult, ProcessRunError> run(
            const ProcessRunRequest& request
        ) const;
    };
}
