#include "gokturk/runtime/RuntimeEngine.hpp"

#include <array>
#include <iostream>
#include <thread>
#include <utility>
#include <vector>

using namespace Gokturk::Runtime;

namespace
{
    bool check(bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "FAILED: " << message << '\n';
            return false;
        }

        return true;
    }

    bool isExpectedExecutionResult(const RuntimeResult& result)
    {
        return
            result.error.code == ErrorCode::InvalidRequest ||
            (
                result.cancelled &&
                result.error.code == ErrorCode::ProcessCancelled
            );
    }
}

int main()
{
    RuntimeEngine engine;

    if (!check(!engine.isRunning(), "Initial engine state"))
        return 1;

    RuntimeRequest invalidRequest;

    const RuntimeResult invalidResult = engine.execute(invalidRequest);

    if (!check(
        !invalidResult.succeeded &&
        invalidResult.error.code == ErrorCode::InvalidRequest,
        "Invalid request handling"))
        return 1;

    auto future = engine.executeAsync(invalidRequest);

    if (!check(future.valid(), "Async future validity"))
        return 1;

    const RuntimeResult asyncResult = future.get();

    if (!check(
        !asyncResult.succeeded &&
        asyncResult.error.hasError(),
        "Async execution result"))
        return 1;

    engine.shutdown();

    const RuntimeResult shutdownResult = engine.execute(invalidRequest);

    if (!check(
        shutdownResult.cancelled &&
        shutdownResult.error.code == ErrorCode::ProcessCancelled,
        "Shutdown behavior"))
        return 1;

    RuntimeEngine sourceEngine;
    RuntimeEngine movedEngine(std::move(sourceEngine));

    if (!check(!movedEngine.isRunning(), "Moved engine state"))
        return 1;

    const RuntimeResult movedResult = sourceEngine.execute(invalidRequest);

    if (!check(
        movedResult.error.code == ErrorCode::InternalError,
        "Moved-from engine behavior"))
        return 1;

    RuntimeEngine concurrentEngine;

    constexpr std::size_t executionCount = 32;
    constexpr std::size_t shutdownThreadCount = 4;

    std::vector<std::future<RuntimeResult>> concurrentFutures;
    concurrentFutures.reserve(executionCount);

    for (std::size_t index = 0; index < executionCount; ++index)
    {
        concurrentFutures.push_back(
            concurrentEngine.executeAsync(invalidRequest)
        );
    }

    std::array<std::thread, shutdownThreadCount> shutdownThreads;

    for (auto& thread : shutdownThreads)
    {
        thread = std::thread(
            [&concurrentEngine]
            {
                concurrentEngine.shutdown();
            }
        );
    }

    for (auto& thread : shutdownThreads)
        thread.join();

    for (auto& executionFuture : concurrentFutures)
    {
        if (!check(executionFuture.valid(), "Concurrent future validity"))
            return 1;

        const RuntimeResult result = executionFuture.get();

        if (!check(
            isExpectedExecutionResult(result),
            "Concurrent execution result"))
            return 1;
    }

    if (!check(
        !concurrentEngine.isRunning(),
        "Engine must not remain running after shutdown"))
        return 1;

    const RuntimeResult postShutdownResult =
        concurrentEngine.execute(invalidRequest);

    if (!check(
        postShutdownResult.cancelled &&
        postShutdownResult.error.code == ErrorCode::ProcessCancelled,
        "Execution after concurrent shutdown"))
        return 1;

    std::cout << "RuntimeEngine tests passed.\n";

    return 0;
}
