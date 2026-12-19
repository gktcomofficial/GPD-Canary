#pragma once

#include "ProcessError.hpp"

#include <chrono>
#include <expected>
#include <memory>
#include <string>
#include <string_view>

namespace Gokturk::Runtime::Process
{
    class ProcessClient
    {
    public:
        ProcessClient();
        ~ProcessClient();

        ProcessClient(const ProcessClient&) = delete;
        ProcessClient& operator=(const ProcessClient&) = delete;

        ProcessClient(ProcessClient&&) noexcept;
        ProcessClient& operator=(ProcessClient&&) noexcept;

        [[nodiscard]]
        std::expected<void, ProcessError> start(
            const std::wstring& executablePath,
            std::chrono::milliseconds timeout = std::chrono::seconds(5)
        );

        [[nodiscard]]
        bool isConnected() const noexcept;

        [[nodiscard]]
        std::expected<std::string, ProcessError> sendRequest(
            std::string_view request,
            std::chrono::milliseconds timeout = std::chrono::seconds(5)
        );

        void shutdown() noexcept;

    private:
        class Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
