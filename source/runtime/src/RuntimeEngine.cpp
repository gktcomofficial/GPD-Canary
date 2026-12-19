#include "gokturk/runtime/RuntimeEngine.hpp"

#include "gokturk/runtime/validation/Validator.hpp"

#include <condition_variable>
#include <exception>
#include <mutex>
#include <utility>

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
    }

    class RuntimeEngine::Impl
    {
    public:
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

            return makeErrorResult(
                ErrorCode::ConfigurationError,
                "Process execution backend is not connected yet."
            );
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
                // Conservatively report running if state cannot be inspected.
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
                // Prevent exceptions from escaping the execution guard.
            }
        }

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
