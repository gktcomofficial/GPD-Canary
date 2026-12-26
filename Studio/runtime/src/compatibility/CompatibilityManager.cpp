#include "gokturk/runtime/compatibility/CompatibilityManager.hpp"

#include <cstddef>
#include <mutex>
#include <utility>

namespace Gokturk::Runtime
{
    namespace
    {
        bool rangesOverlap(
            const VersionRange& left,
            const VersionRange& right
        ) noexcept
        {
            if (left.hasMaximum && right.hasMinimum &&
                left.maximum < right.minimum)
                return false;

            if (right.hasMaximum && left.hasMinimum &&
                right.maximum < left.minimum)
                return false;

            return true;
        }
    }

    bool CompatibilityManager::registerPolicy(
        CompatibilityPolicy policy
    )
    {
        if (policy.technology.empty() || policy.versionRules.empty())
            return false;

        for (std::size_t i = 0; i < policy.versionRules.size(); ++i)
        {
            const auto& current = policy.versionRules[i].versions;

            if (current.hasMinimum && current.hasMaximum &&
                current.minimum > current.maximum)
                return false;

            for (std::size_t j = i + 1; j < policy.versionRules.size(); ++j)
            {
                if (rangesOverlap(current, policy.versionRules[j].versions))
                    return false;
            }
        }

        const std::string technology = policy.technology;

        std::unique_lock lock(m_mutex);

        const auto result = m_policies.emplace(
            technology,
            std::move(policy)
        );

        return result.second;
    }

    bool CompatibilityManager::removePolicy(
        const std::string& technology
    )
    {
        std::unique_lock lock(m_mutex);
        return m_policies.erase(technology) > 0;
    }

    std::optional<CompatibilityPolicy>
    CompatibilityManager::getPolicy(
        const std::string& technology
    ) const
    {
        std::shared_lock lock(m_mutex);

        const auto iterator = m_policies.find(technology);

        if (iterator == m_policies.end())
            return std::nullopt;

        return iterator->second;
    }

    CompatibilityStatus CompatibilityManager::evaluate(
        const std::string& technology,
        const Version& version
    ) const
    {
        std::shared_lock lock(m_mutex);

        const auto iterator = m_policies.find(technology);

        if (iterator == m_policies.end())
            return CompatibilityStatus::Unsupported;

        const auto& policy = iterator->second;

        if (!policy.enabled)
            return CompatibilityStatus::DetectionOnly;

        for (const auto& rule : policy.versionRules)
        {
            if (rule.versions.contains(version))
                return rule.status;
        }

        return CompatibilityStatus::Unsupported;
    }

    bool CompatibilityManager::contains(
        const std::string& technology
    ) const
    {
        std::shared_lock lock(m_mutex);
        return m_policies.contains(technology);
    }
}

