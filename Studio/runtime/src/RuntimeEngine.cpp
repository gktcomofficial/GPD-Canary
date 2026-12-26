#include "gokturk/runtime/RuntimeEngine.hpp"

#include "gokturk/runtime/validation/Validator.hpp"
#include "gokturk/runtime/process/ProcessRunner.hpp"
#include "gokturk/runtime/toolchain/ToolchainDetector.hpp"
#include "gokturk/runtime/toolchain/ToolchainVerifier.hpp"

#include <algorithm>
#include <condition_variable>
#include <exception>
#include <filesystem>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace Gokturk::Runtime
{
    namespace
    {
        [[nodiscard]]
        RuntimeResult makeErrorResult(
            const ErrorCode code,
            std::string message,
            const char* component = "RuntimeEngine")
        {
            RuntimeResult result;
            result.error = {
                code,
                std::move(message),
                component
            };

            return result;
        }

        [[nodiscard]]
        RuntimeResult makeCancelledResult()
        {
            RuntimeResult result;
            result.cancelled = true;
            result.error = {
                ErrorCode::ProcessCancelled,
                "Runtime Engine is shutting down.",
                "RuntimeEngine"
            };

            return result;
        }

        [[nodiscard]]
        std::string pathToUtf8(
            const std::filesystem::path& path)
        {
            const auto value = path.u8string();

            return std::string(
                reinterpret_cast<const char*>(value.data()),
                value.size()
            );
        }

        [[nodiscard]]
        ErrorCode mapProcessError(
            Process::ProcessRunErrorCode code)
        {
            using ProcessError = Process::ProcessRunErrorCode;

            switch (code)
            {
                case ProcessError::InvalidRequest:
                    return ErrorCode::InvalidRequest;

                case ProcessError::StartFailed:
                    return ErrorCode::ProcessStartFailed;

                case ProcessError::Timeout:
                    return ErrorCode::ProcessTimeout;

                case ProcessError::InternalError:
                    return ErrorCode::InternalError;

                case ProcessError::None:
                    return ErrorCode::None;

                default:
                    return ErrorCode::ProcessExecutionFailed;
            }
        }
    }

    class RuntimeEngine::Impl
    {
    public:
        Impl()
        {
            ToolchainDetector detector(m_toolchainRegistry);
            (void)detector.detect();

            ToolchainVerifier verifier;

            auto detected =
                m_toolchainRegistry.getToolchains(Language::Python);

            for (auto& toolchain : detected)
            {
                if (verifier.verify(toolchain).succeeded)
                {
                    m_pythonInterpreters.push_back(
                        std::move(toolchain)
                    );
                }
            }

            std::sort(
                m_pythonInterpreters.begin(),
                m_pythonInterpreters.end(),
                [](const ToolchainDescriptor& left,
                   const ToolchainDescriptor& right)
                {
                    const auto priority = [](const std::string& id)
                    {
                        if (id.starts_with("python-launcher:"))
                            return 0;

                        if (id.starts_with("python:"))
                            return 1;

                        if (id.starts_with("python3:"))
                            return 2;

                        return 3;
                    };

                    return priority(left.id) < priority(right.id);
                }
            );
        }

        [[nodiscard]]
        RuntimeResult execute(const RuntimeRequest& request)
        {
            if (!beginExecution())
                return makeCancelledResult();

            struct ExecutionGuard
            {
                Impl& owner;

                ~ExecutionGuard() noexcept
                {
                    owner.finishExecution();
                }
            } guard{ *this };

            if (const auto validationError = Validator::validate(request))
            {
                return makeErrorResult(
                    ErrorCode::InvalidRequest,
                    *validationError,
                    "Validator"
                );
            }

            if (request.language != Language::Python)
            {
                return makeErrorResult(
                    ErrorCode::UnsupportedLanguage,
                    "This runtime execution backend currently supports Python only."
                );
            }

            if (m_pythonInterpreters.empty())
            {
                return makeErrorResult(
                    ErrorCode::ToolchainNotFound,
                    "No verified Python interpreter was found in PATH.",
                    "ToolchainDetector"
                );
            }

            const auto& interpreter = m_pythonInterpreters.front();

            Process::ProcessRunRequest processRequest;
            processRequest.executablePath =
                interpreter.executablePath;

            processRequest.arguments =
                interpreter.defaultArguments;

            processRequest.arguments.push_back(
                pathToUtf8(request.sourceFile)
            );

            processRequest.arguments.insert(
                processRequest.arguments.end(),
                request.arguments.begin(),
                request.arguments.end()
            );

            processRequest.workingDirectory =
                request.workingDirectory.empty()
                    ? request.sourceFile.parent_path()
                    : request.workingDirectory;

            processRequest.timeout = request.timeout;

            processRequest.maxOutputBytes =
                4 * 1024 * 1024;

            Process::ProcessRunner runner;

            auto processResult = runner.run(processRequest);

            if (!processResult)
            {
                RuntimeResult result;

                result.timedOut =
                    processResult.error().code ==
                    Process::ProcessRunErrorCode::Timeout;

                result.error = {
                    mapProcessError(processResult.error().code),
                    processResult.error().message,
                    "ProcessRunner"
                };

                return result;
            }

            RuntimeResult result;

            result.exitCode = processResult->exitCode;
            result.standardOutput =
                std::move(processResult->standardOutput);

            result.standardError =
                std::move(processResult->standardError);

            result.executionTime =
                processResult->executionTime;

            result.succeeded = result.exitCode == 0;

            if (!result.succeeded)
            {
                result.error = {
                    ErrorCode::ProcessExecutionFailed,
                    "Python process exited with code " +
                        std::to_string(result.exitCode) + ".",
                    "Python"
                };
            }

            return result;
        }

        void shutdown() noexcept
        {
            try
            {
                {
                    std::lock_guard lock(m_lifecycleMutex);
                    m_shutdown = true;
                }

                std::unique_lock lock(m_activeMutex);

                m_activeCondition.wait(
                    lock,
                    [this]
                    {
                        return m_activeExecutions == 0;
                    }
                );
            }
            catch (...)
            {
                // Shutdown must not propagate exceptions.
            }
        }

        [[nodiscard]]
        bool isRunning() const noexcept
        {
            try
            {
                std::lock_guard lock(m_activeMutex);
                return m_activeExecutions > 0;
            }
            catch (...)
            {
                return true;
            }
        }

    private:
        [[nodiscard]]
        bool beginExecution()
        {
            std::lock_guard lifecycleLock(m_lifecycleMutex);

            if (m_shutdown)
                return false;

            std::lock_guard activeLock(m_activeMutex);
            ++m_activeExecutions;

            return true;
        }

        void finishExecution() noexcept
        {
            try
            {
                {
                    std::lock_guard lock(m_activeMutex);

                    if (m_activeExecutions > 0)
                        --m_activeExecutions;
                }

                m_activeCondition.notify_all();
            }
            catch (...)
            {
            }
        }

        ToolchainRegistry m_toolchainRegistry;
        std::vector<ToolchainDescriptor> m_pythonInterpreters;

        mutable std::mutex m_activeMutex;
        std::condition_variable m_activeCondition;
        std::size_t m_activeExecutions{ 0 };

        std::mutex m_lifecycleMutex;
        bool m_shutdown{ false };
    };

    RuntimeEngine::RuntimeEngine()
        : m_impl(std::make_shared<Impl>())
    {
    }

    RuntimeEngine::~RuntimeEngine()
    {
        shutdown();
    }

    RuntimeEngine::RuntimeEngine(RuntimeEngine&& other) noexcept
        : m_impl(std::move(other.m_impl))
    {
    }

    RuntimeEngine& RuntimeEngine::operator=(RuntimeEngine&& other) noexcept
    {
        if (this == &other)
            return *this;

        shutdown();
        m_impl = std::move(other.m_impl);

        return *this;
    }

    RuntimeResult RuntimeEngine::execute(const RuntimeRequest& request)
    {
        const auto impl = m_impl;

        if (!impl)
        {
            return makeErrorResult(
                ErrorCode::InternalError,
                "Runtime Engine is not initialized."
            );
        }

        try
        {
            return impl->execute(request);
        }
        catch (const std::exception& exception)
        {
            return makeErrorResult(
                ErrorCode::InternalError,
                std::string("Runtime execution failed unexpectedly: ") +
                    exception.what()
            );
        }
        catch (...)
        {
            return makeErrorResult(
                ErrorCode::InternalError,
                "Runtime execution failed due to an unknown exception."
            );
        }
    }

    std::future<RuntimeResult> RuntimeEngine::executeAsync(
        RuntimeRequest request)
    {
        const auto impl = m_impl;

        try
        {
            return std::async(
                std::launch::async,
                [impl, request = std::move(request)]() -> RuntimeResult
                {
                    if (!impl)
                    {
                        return makeErrorResult(
                            ErrorCode::InternalError,
                            "Runtime Engine is not initialized."
                        );
                    }

                    try
                    {
                        return impl->execute(request);
                    }
                    catch (const std::exception& exception)
                    {
                        return makeErrorResult(
                            ErrorCode::InternalError,
                            std::string("Asynchronous runtime execution failed: ") +
                                exception.what()
                        );
                    }
                    catch (...)
                    {
                        return makeErrorResult(
                            ErrorCode::InternalError,
                            "Asynchronous runtime execution failed due to an unknown exception."
                        );
                    }
                }
            );
        }
        catch (const std::exception& exception)
        {
            std::promise<RuntimeResult> promise;
            auto future = promise.get_future();

            promise.set_value(
                makeErrorResult(
                    ErrorCode::InternalError,
                    std::string("Failed to start asynchronous execution: ") +
                        exception.what()
                )
            );

            return future;
        }
        catch (...)
        {
            std::promise<RuntimeResult> promise;
            auto future = promise.get_future();

            promise.set_value(
                makeErrorResult(
                    ErrorCode::InternalError,
                    "Failed to start asynchronous execution."
                )
            );

            return future;
        }
    }

    void RuntimeEngine::shutdown() noexcept
    {
        if (m_impl)
            m_impl->shutdown();
    }

    bool RuntimeEngine::isRunning() const noexcept
    {
        return m_impl && m_impl->isRunning();
    }
}

