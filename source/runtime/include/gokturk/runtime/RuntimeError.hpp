#pragma once

#include <cstdint>
#include <string>

namespace Gokturk::Runtime
{
    enum class ErrorCode : std::uint16_t
    {
        None = 0,

        InvalidRequest,
        UnsupportedLanguage,

        RuntimeNotFound,
        ToolchainNotFound,

        ProcessStartFailed,
        ProcessExecutionFailed,
        ProcessTimeout,
        ProcessCancelled,

        PermissionDenied,
        ConfigurationError,

        InternalError
    };

    struct RuntimeError
    {
        ErrorCode code{ ErrorCode::None };
        std::string message;
        std::string component;

        [[nodiscard]]
        bool hasError() const noexcept
        {
            return code != ErrorCode::None;
        }

        explicit operator bool() const noexcept
        {
            return hasError();
        }
    };
}
