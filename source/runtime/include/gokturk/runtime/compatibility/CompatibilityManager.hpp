#pragma once

#include "CompatibilityPolicy.hpp"

#include <optional>
#include <shared_mutex>
#include <string>
#include <unordered_map>

namespace Gokturk::Runtime
{
    class CompatibilityManager
    {
    public:
        CompatibilityManager() = default;

        CompatibilityManager(const CompatibilityManager&) = delete;
        CompatibilityManager& operator=(const CompatibilityManager&) = delete;

        [[nodiscard]]
        bool registerPolicy(CompatibilityPolicy policy);

        [[nodiscard]]
        bool removePolicy(const std::string& technology);

        [[nodiscard]]
        std::optional<CompatibilityPolicy> getPolicy(
            const std::string& technology
        ) const;

        [[nodiscard]]
        CompatibilityStatus evaluate(
            const std::string& technology,
            const Version& version
        ) const;

        [[nodiscard]]
        bool contains(const std::string& technology) const;

    private:
        mutable std::shared_mutex m_mutex;

        std::unordered_map<
            std::string,
            CompatibilityPolicy
        > m_policies;
    };
}
