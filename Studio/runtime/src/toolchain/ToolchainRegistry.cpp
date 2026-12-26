#include "gokturk/runtime/toolchain/ToolchainRegistry.hpp"

#include <mutex>
#include <utility>

namespace Gokturk::Runtime
{
    bool ToolchainRegistry::registerToolchain(
        ToolchainDescriptor descriptor)
    {
        if (!descriptor.isValid())
            return false;

        std::unique_lock lock(m_mutex);

        const std::string id = descriptor.id;

        return m_toolchains.emplace(
            id,
            std::move(descriptor)
        ).second;
    }

    bool ToolchainRegistry::removeToolchain(
        const std::string& id)
    {
        if (id.empty())
            return false;

        std::unique_lock lock(m_mutex);

        return m_toolchains.erase(id) > 0;
    }

    std::optional<ToolchainDescriptor>
    ToolchainRegistry::getToolchain(
        const std::string& id) const
    {
        std::shared_lock lock(m_mutex);

        const auto iterator = m_toolchains.find(id);

        if (iterator == m_toolchains.end())
            return std::nullopt;

        return iterator->second;
    }

    std::vector<ToolchainDescriptor>
    ToolchainRegistry::getToolchains(Language language) const
    {
        std::vector<ToolchainDescriptor> result;

        if (language == Language::Unknown)
            return result;

        std::shared_lock lock(m_mutex);

        for (const auto& [id, descriptor] : m_toolchains)
        {
            if (descriptor.language == language &&
                descriptor.kind != ToolchainKind::BuildTool)
            {
                result.push_back(descriptor);
            }
        }

        return result;
    }

    std::vector<ToolchainDescriptor>
    ToolchainRegistry::getBuildTools() const
    {
        std::vector<ToolchainDescriptor> result;

        std::shared_lock lock(m_mutex);

        for (const auto& [id, descriptor] : m_toolchains)
        {
            if (descriptor.kind == ToolchainKind::BuildTool)
                result.push_back(descriptor);
        }

        return result;
    }

    std::size_t ToolchainRegistry::size() const
    {
        std::shared_lock lock(m_mutex);

        return m_toolchains.size();
    }
}