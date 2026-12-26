#pragma once

#include <string>

namespace Gokturk::Runtime::Process
{
    enum class ProcessErrorCode
    {
        None = 0,
        InvalidArgument,
        AlreadyRunning,
        StartFailed,
        ConnectionFailed,
        WriteFailed,
        ReadFailed,
        Timeout,
        ProcessExited,
        ResponseTooLarge,
        ProtocolError,
        ShutdownFailed,
        InternalError
    };

    struct ProcessError
    {
        ProcessErrorCode code{ ProcessErrorCode::None };
        std::string message;

        [[nodiscard]]
        bool hasError() const noexcept
        {
            return code != ProcessErrorCode::None;
        }
    };
}
