#pragma once

#include <stop_token>

namespace Gokturk::Runtime
{
    class RuntimeCancellation
    {
    public:
        RuntimeCancellation() = default;

        RuntimeCancellation(const RuntimeCancellation&) = delete;
        RuntimeCancellation& operator=(const RuntimeCancellation&) = delete;

        [[nodiscard]]
        std::stop_token token() const noexcept
        {
            return m_source.get_token();
        }

        [[nodiscard]]
        bool requestCancellation() noexcept
        {
            return m_source.request_stop();
        }

        [[nodiscard]]
        bool isCancellationRequested() const noexcept
        {
            return m_source.stop_requested();
        }

    private:
        std::stop_source m_source;
    };
}
