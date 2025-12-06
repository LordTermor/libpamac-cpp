// Copyright 2025 agrinev.
// SPDX-License-Identifier: GPL-3.0-only

/*
 * Updates class - wrapper for PamacUpdates.
 * Provides access to available package updates from various sources.
 */

#pragma once

#include "pamac/alpm_package.hpp"
#include "pamac/internal/glib_utils.hpp"

#include <pamac.h>

#include <memory>
#include <vector>

namespace pamac {

/**
 * Wrapper for PamacUpdates.
 * 
 * Provides categorized access to package updates from:
 * - Official repositories
 * - AUR (Arch User Repository)
 * - Flatpak
 * - Out-of-date packages
 * 
 * Usage:
 *   auto updates = db.get_updates();
 *   for (const auto& pkg : updates.repos_updates()) {
 *       fmt::print("Update available: {}\n", pkg->name());
 *   }
 */
class Updates {
    std::shared_ptr<PamacUpdates> m_ptr;

public:
    /**
     * Construct an Updates wrapper.
     * @param ptr PamacUpdates pointer (ownership is taken)
     */
    explicit Updates(PamacUpdates* ptr)
        : m_ptr(utils::wrap_gobject_ptr(ptr))
    {
    }

    ~Updates() = default;

    // Copyable and movable (shared ownership)
    Updates(const Updates&) = default;
    Updates& operator=(const Updates&) = default;
    Updates(Updates&&) noexcept = default;
    Updates& operator=(Updates&&) noexcept = default;

    // ========================================================================
    // Repository updates
    // ========================================================================

    /**
     * Get updates available from official repositories.
     * @return Vector of packages with available updates
     */
    [[nodiscard]] std::vector<AlpmPackagePtr> repos_updates() const
    {
        if (!m_ptr) return {};
        return utils::to_packages<AlpmPackagePtr>(
            pamac_updates_get_repos_updates(m_ptr.get()),
            [](auto* p) { return AlpmPackage::create(static_cast<PamacAlpmPackage*>(p)); });
    }

    /**
     * Get ignored repository updates.
     * Packages in IgnorePkg or IgnoreGroup in pacman.conf.
     * @return Vector of ignored packages with updates
     */
    [[nodiscard]] std::vector<AlpmPackagePtr> ignored_repos_updates() const
    {
        if (!m_ptr) return {};
        return utils::to_packages<AlpmPackagePtr>(
            pamac_updates_get_ignored_repos_updates(m_ptr.get()),
            [](auto* p) { return AlpmPackage::create(static_cast<PamacAlpmPackage*>(p)); });
    }

    // ========================================================================
    // Out-of-date packages
    // ========================================================================

    /**
     * Get packages that are out of date (no longer in repos).
     * @return Vector of out-of-date packages
     */
    [[nodiscard]] std::vector<AlpmPackagePtr> outofdate() const
    {
        if (!m_ptr) return {};
        return utils::to_packages<AlpmPackagePtr>(
            pamac_updates_get_outofdate(m_ptr.get()),
            [](auto* p) { return AlpmPackage::create(static_cast<PamacAlpmPackage*>(p)); });
    }

    // ========================================================================
    // Aggregate methods
    // ========================================================================

    /**
     * Get total count of all available updates.
     * @return Total number of updates (repos + AUR + flatpak)
     */
    [[nodiscard]] std::size_t total_count() const
    {
        if (!m_ptr) return 0;
        
        std::size_t count = 0;
        
        auto* repos = pamac_updates_get_repos_updates(m_ptr.get());
        if (repos) count += repos->len;
        
        auto* aur = pamac_updates_get_aur_updates(m_ptr.get());
        if (aur) count += aur->len;
        
        auto* flatpak = pamac_updates_get_flatpak_updates(m_ptr.get());
        if (flatpak) count += flatpak->len;
        
        return count;
    }

    /**
     * Get total count of all available updates (alias for total_count).
     * @return Total number of updates (repos + AUR + flatpak)
     */
    [[nodiscard]] std::size_t total_updates() const
    {
        return total_count();
    }

    /**
     * Check if any updates are available.
     * @return true if at least one update is available
     */
    [[nodiscard]] bool has_updates() const
    {
        if (!m_ptr) return false;
        
        auto* repos = pamac_updates_get_repos_updates(m_ptr.get());
        if (repos && repos->len > 0) return true;
        
        auto* aur = pamac_updates_get_aur_updates(m_ptr.get());
        if (aur && aur->len > 0) return true;
        
        auto* flatpak = pamac_updates_get_flatpak_updates(m_ptr.get());
        if (flatpak && flatpak->len > 0) return true;
        
        return false;
    }

    /**
     * Check if the Updates object is valid.
     * @return true if the underlying pointer is valid
     */
    [[nodiscard]] bool is_valid() const noexcept
    {
        return m_ptr != nullptr;
    }

    /**
     * Bool conversion - checks if valid and has updates.
     */
    [[nodiscard]] explicit operator bool() const noexcept
    {
        return is_valid() && has_updates();
    }

    /**
     * Access raw C pointer for interop with C API.
     * @return Raw PamacUpdates pointer (not owning)
     */
    [[nodiscard]] PamacUpdates* c_ptr() const noexcept
    {
        return m_ptr.get();
    }
};

} // namespace pamac
