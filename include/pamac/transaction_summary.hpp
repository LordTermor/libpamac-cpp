// Copyright 2025 agrinev.
// SPDX-License-Identifier: GPL-3.0-only

/*
 * TransactionSummary class - wrapper for PamacTransactionSummary.
 * Provides details about what a transaction will do before execution.
 */

#pragma once

#include "pamac/alpm_package.hpp"
#include "pamac/internal/glib_utils.hpp"
#include "pamac/internal/macros.hpp"
#include "pamac/package.hpp"

#include <pamac.h>

#include <memory>
#include <string>
#include <vector>

namespace pamac {

/**
 * Summary of operations a transaction will perform.
 * 
 * Provides access to:
 * - Packages to install/upgrade/downgrade/reinstall/remove
 * - Packages to build from source (AUR)
 * - Conflicts that will be resolved
 * - Package files to load
 */
class TransactionSummary {
    std::shared_ptr<PamacTransactionSummary> m_ptr;

public:
    /**
     * Construct a TransactionSummary wrapper.
     * @param ptr PamacTransactionSummary pointer (ownership is taken)
     */
    explicit TransactionSummary(PamacTransactionSummary* ptr)
        : m_ptr(utils::wrap_gobject_ptr(ptr))
    {
    }

    ~TransactionSummary() = default;

    // Copyable and movable (shared ownership)
    TransactionSummary(const TransactionSummary&) = default;
    TransactionSummary& operator=(const TransactionSummary&) = default;
    TransactionSummary(TransactionSummary&&) noexcept = default;
    TransactionSummary& operator=(TransactionSummary&&) noexcept = default;

    // ========================================================================
    // Package operations
    // ========================================================================

    /**
     * Packages that will be installed.
     */
    [[nodiscard]] std::vector<PackagePtr> to_install() const
    {
        if (!m_ptr) return {};
        return utils::to_packages<PackagePtr>(
            pamac_transaction_summary_get_to_install(m_ptr.get()),
            [](auto* p) { return Package::create(static_cast<PamacPackage*>(p)); });
    }

    /**
     * Packages that will be upgraded.
     */
    [[nodiscard]] std::vector<PackagePtr> to_upgrade() const
    {
        if (!m_ptr) return {};
        return utils::to_packages<PackagePtr>(
            pamac_transaction_summary_get_to_upgrade(m_ptr.get()),
            [](auto* p) { return Package::create(static_cast<PamacPackage*>(p)); });
    }

    /**
     * Packages that will be downgraded.
     */
    [[nodiscard]] std::vector<PackagePtr> to_downgrade() const
    {
        if (!m_ptr) return {};
        return utils::to_packages<PackagePtr>(
            pamac_transaction_summary_get_to_downgrade(m_ptr.get()),
            [](auto* p) { return Package::create(static_cast<PamacPackage*>(p)); });
    }

    /**
     * Packages that will be reinstalled.
     */
    [[nodiscard]] std::vector<PackagePtr> to_reinstall() const
    {
        if (!m_ptr) return {};
        return utils::to_packages<PackagePtr>(
            pamac_transaction_summary_get_to_reinstall(m_ptr.get()),
            [](auto* p) { return Package::create(static_cast<PamacPackage*>(p)); });
    }

    /**
     * Packages that will be removed.
     */
    [[nodiscard]] std::vector<PackagePtr> to_remove() const
    {
        if (!m_ptr) return {};
        return utils::to_packages<PackagePtr>(
            pamac_transaction_summary_get_to_remove(m_ptr.get()),
            [](auto* p) { return Package::create(static_cast<PamacPackage*>(p)); });
    }

    /**
     * Packages that will be built from source.
     */
    [[nodiscard]] std::vector<PackagePtr> to_build() const
    {
        if (!m_ptr) return {};
        return utils::to_packages<PackagePtr>(
            pamac_transaction_summary_get_to_build(m_ptr.get()),
            [](auto* p) { return Package::create(static_cast<PamacPackage*>(p)); });
    }

    /**
     * Packages that will be removed due to conflicts.
     */
    [[nodiscard]] std::vector<PackagePtr> conflicts_to_remove() const
    {
        if (!m_ptr) return {};
        return utils::to_packages<PackagePtr>(
            pamac_transaction_summary_get_conflicts_to_remove(m_ptr.get()),
            [](auto* p) { return Package::create(static_cast<PamacPackage*>(p)); });
    }

    // ========================================================================
    // Internal data (for AUR builds and file loading)
    // ========================================================================

    /**
     * AUR package bases to build.
     * @note Internal property
     */
    PAMAC_CPP_STRINGLIST_PROPERTY_RO(aur_pkgbases_to_build, "aur-pkgbases-to-build")

    /**
     * Package files to load.
     * @note Internal property
     */
    PAMAC_CPP_STRINGLIST_PROPERTY_RO(to_load, "to-load")

    // ========================================================================
    // Utility methods
    // ========================================================================

    /**
     * Check if this transaction will do anything.
     */
    [[nodiscard]] bool is_empty() const
    {
        if (!m_ptr) return true;
        
        return to_install().empty() && 
               to_upgrade().empty() && 
               to_downgrade().empty() && 
               to_reinstall().empty() && 
               to_remove().empty() && 
               to_build().empty();
    }

    /**
     * Get total number of package operations.
     */
    [[nodiscard]] std::size_t total_operations() const
    {
        return to_install().size() + 
               to_upgrade().size() + 
               to_downgrade().size() + 
               to_reinstall().size() + 
               to_remove().size() + 
               to_build().size();
    }

    /**
     * Check if the summary is valid.
     */
    [[nodiscard]] bool is_valid() const noexcept
    {
        return m_ptr != nullptr;
    }

    /**
     * Bool conversion - checks validity.
     */
    [[nodiscard]] explicit operator bool() const noexcept
    {
        return is_valid();
    }

    /**
     * Access raw C pointer for interop with C API.
     */
    [[nodiscard]] PamacTransactionSummary* c_ptr() const noexcept
    {
        return m_ptr.get();
    }
};

} // namespace pamac
