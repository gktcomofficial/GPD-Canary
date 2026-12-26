#pragma once

#include "RuntimeRequest.hpp"
#include "RuntimeResult.hpp"

#include <future>
#include <memory>

namespace Gokturk::Runtime
{
    class RuntimeEngine
    {
    public:
        RuntimeEngine();
        ~RuntimeEngine();

        RuntimeEngine(const RuntimeEngine&) = delete;
        RuntimeEngine& operator=(const RuntimeEngine&) = delete;

        RuntimeEngine(RuntimeEngine&&) noexcept;
        RuntimeEngine& operator=(RuntimeEngine&&) noexcept;

        [[nodiscard]]
        RuntimeResult execute(const RuntimeRequest& request);

        [[nodiscard]]
        std::future<RuntimeResult> executeAsync(
            RuntimeRequest request
        );

        void shutdown() noexcept;

        [[nodiscard]]
        bool isRunning() const noexcept;

    private:
        class Impl;
        std::shared_ptr<Impl> m_impl;
    };
}

