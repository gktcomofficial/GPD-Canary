#pragma once

#include "ToolchainDescriptor.hpp"
#include "ToolchainVerificationResult.hpp"

#include <chrono>

namespace Gokturk::Runtime
{
    class ToolchainVerifier
    {
    public:
        explicit ToolchainVerifier(
            std::chrono::milliseconds timeout =
                std::chrono::seconds(5)
        );

        [[nodiscard]]
        ToolchainVerificationResult verify(
            ToolchainDescriptor& toolchain
        ) const;

    private:
        std::chrono::milliseconds m_timeout;
    };
}
