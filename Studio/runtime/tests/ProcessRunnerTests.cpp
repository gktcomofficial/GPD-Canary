#include "gokturk/runtime/process/ProcessRunner.hpp"


#include <windows.h>
#include <atomic>
#include <filesystem>
#include <iostream>
#include <string>
#include <thread>
#include <vector>
#include <utility>

#include <fstream>
using namespace Gokturk::Runtime::Process;

namespace
{
    int failures = 0;

    void check(bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "[FAIL] " << message << '\n';
            ++failures;
        }
        else
        {
            std::cout << "[PASS] " << message << '\n';
        }
    }

    ProcessRunRequest createRequest(
        const std::filesystem::path& helper,
        std::vector<std::string> arguments
    )
    {
        ProcessRunRequest request;
        request.executablePath = helper;
        request.arguments = std::move(arguments);
        request.timeout = std::chrono::seconds(5);
        request.maxOutputBytes = 1024 * 1024;
        return request;
    }

    void testStandardOutput(const std::filesystem::path& helper)
    {
        ProcessRunner runner;
        auto request = createRequest(helper, { "stdout" });
        const auto result = runner.run(request);

        check(result.has_value(), "Standard output process succeeds");

        if (result)
        {

            check(
                [&result]()
                {
                    std::string output = result->standardOutput;
                    std::size_t position = 0;

                    while ((position = output.find("\r\n", position)) != std::string::npos)
                    {
                        output.replace(position, 2, "\n");
                        ++position;
                    }

                    return output;
                }() == "PROCESS_RUNNER_STDOUT_OK",
                "Standard output is captured"
            );
            check(result->exitCode == 0, "Standard output process exit code");
        }
    }

    void testStandardError(const std::filesystem::path& helper)
    {
        ProcessRunner runner;
        auto request = createRequest(helper, { "stderr" });
        const auto result = runner.run(request);

        check(result.has_value(), "Standard error process succeeds");

        if (result)
        {
            check(
                result->standardError == "PROCESS_RUNNER_STDERR_OK",
                "Standard error is captured"
            );
        }
    }

    void testExitCode(const std::filesystem::path& helper)
    {
        ProcessRunner runner;
        auto request = createRequest(helper, { "exit", "23" });
        const auto result = runner.run(request);

        check(result.has_value(), "Exit code process runs");

        if (result)
            check(result->exitCode == 23, "Non-zero exit code is preserved");
    }

    void testArguments(const std::filesystem::path& helper)
    {
        ProcessRunner runner;
        auto request = createRequest(
            helper,
            { "args", "hello world", "quote\"value", "plain" }
        );

        const auto result = runner.run(request);

        check(result.has_value(), "Argument process succeeds");

        if (result)
        {

            check(
                [&result]()
                {
                    std::string output = result->standardOutput;
                    std::size_t position = 0;

                    while ((position = output.find("\r\n", position)) != std::string::npos)
                    {
                        output.replace(position, 2, "\n");
                        ++position;
                    }

                    return output;
                }() ==
                    "hello world\nquote\"value\nplain\n",
                "Arguments with spaces and quotes are preserved"
            );
        }
    }

    void testInvalidExecutable()
    {
        ProcessRunner runner;
        ProcessRunRequest request;
        request.executablePath =
            std::filesystem::temp_directory_path() /
            "GPD_NON_EXISTENT_PROCESS_RUNNER.exe";

        const auto result = runner.run(request);

        check(!result.has_value(), "Invalid executable is rejected");

        if (!result)
        {
            check(
                result.error().code == ProcessRunErrorCode::InvalidRequest,
                "Invalid executable returns InvalidRequest"
            );
        }
    }

    void testTimeout(const std::filesystem::path& helper)
    {
        ProcessRunner runner;
        auto request = createRequest(helper, { "sleep" });
        request.timeout = std::chrono::milliseconds(150);

        const auto result = runner.run(request);

        check(!result.has_value(), "Long-running process times out");

        if (!result)
        {
            check(
                result.error().code == ProcessRunErrorCode::Timeout,
                "Timeout returns Timeout error"
            );
        }
    }

    void testChildProcessTermination(const std::filesystem::path& helper)
    {
        const auto pidFile =
            std::filesystem::temp_directory_path() /
            ("gpd-process-runner-child-" +
             std::to_string(GetCurrentProcessId()) + ".pid");

        std::error_code ignored;
        std::filesystem::remove(pidFile, ignored);

        std::atomic_bool watcherDone{ false };
        HANDLE childHandle = nullptr;
        DWORD childPid = 0;

        std::thread watcher([&]()
        {
            while (!watcherDone.load(std::memory_order_acquire))
            {
                {
                    std::ifstream input(pidFile);

                    if (input >> childPid && childPid != 0)
                    {
                        childHandle = OpenProcess(
                            SYNCHRONIZE,
                            FALSE,
                            childPid);

                        if (childHandle)
                            return;
                    }
                }

                std::this_thread::sleep_for(
                    std::chrono::milliseconds(1));
            }
        });

        ProcessRunner runner;
        auto request = createRequest(
            helper,
            { "spawn-child", pidFile.string() });

        request.timeout = std::chrono::milliseconds(1500);

        const auto result = runner.run(request);

        watcherDone.store(true, std::memory_order_release);
        watcher.join();

        check(
            !result.has_value() &&
                result.error().code == ProcessRunErrorCode::Timeout,
            "Parent process timeout is reported");

        {
            std::ifstream input(pidFile);
            input >> childPid;
        }

        check(childPid != 0, "Child process PID was recorded");
        check(
            childHandle != nullptr,
            "Child process handle was captured while running");

        if (childHandle)
        {
            const DWORD wait = WaitForSingleObject(childHandle, 5000);

            check(
                wait == WAIT_OBJECT_0,
                "Job Object terminates descendant processes");

            CloseHandle(childHandle);
        }

        std::filesystem::remove(pidFile, ignored);
    }

    void testOutputLimit(const std::filesystem::path& helper)
    {
        ProcessRunner runner;
        auto request = createRequest(helper, { "large-output" });
        request.maxOutputBytes = 128;

        const auto result = runner.run(request);

        check(!result.has_value(), "Excessive output is rejected");

        if (!result)
        {
            check(
                result.error().code == ProcessRunErrorCode::OutputLimitExceeded,
                "Output limit returns OutputLimitExceeded"
            );
        }
    }
}

int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cerr << "Usage: GokturkProcessRunnerTests <helper-path>\n";
        return 2;
    }

    const std::filesystem::path helper = argv[1];

    testStandardOutput(helper);
    testStandardError(helper);
    testExitCode(helper);
    testArguments(helper);
    testInvalidExecutable();
    testTimeout(helper);
    testChildProcessTermination(helper);
    testOutputLimit(helper);

    if (failures != 0)
    {
        std::cerr << failures << " test assertion(s) failed.\n";
        return 1;
    }

    std::cout << "All ProcessRunner tests passed.\n";
    return 0;
}




