#pragma once

#include "ToolchainDescriptor.hpp"

#include <cstddef>
#include <optional>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace Gokturk::Runtime
{
    class ToolchainRegistry
    {
    public:
        ToolchainRegistry() = default;

        ToolchainRegistry(const ToolchainRegistry&) = delete;
        ToolchainRegistry& operator=(const ToolchainRegistry&) = delete;

        [[nodiscard]]
        bool registerToolchain(ToolchainDescriptor descriptor);

        [[nodiscard]]
        bool removeToolchain(const std::string& id);

        [[nodiscard]]
        std::optional<ToolchainDescriptor> getToolchain(
            const std::string& id
        ) const;

        [[nodiscard]]
        std::vector<ToolchainDescriptor> getToolchains(
            Language language
        ) const;

        [[nodiscard]]
        std::vector<ToolchainDescriptor> getBuildTools() const;

        [[nodiscard]]
        std::size_t size() const;

    private:
        mutable std::shared_mutex m_mutex;

        std::unordered_map<
            std::string,
            ToolchainDescriptor
        > m_toolchains;
    };
}