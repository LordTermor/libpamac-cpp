// Copyright 2025 agrinev.
// SPDX-License-Identifier: GPL-3.0-only

/*
 * AlpmPackage class - ALPM (Arch Linux Package Manager) package wrapper.
 * Extends Package with ALPM-specific properties like dependencies, groups, etc.
 */

#pragma once

#include "pamac/awaitable.hpp"
#include "pamac/package.hpp"

#include <pamac.h>

namespace pamac {

/**
 * ALPM package wrapper.
 * 
 * Extends the base Package class with ALPM-specific properties such as
 * dependencies, groups, packager information, and file listings.
 * 
 * This is the primary package type for packages from official repositories
 * and local/foreign packages.
 */
class AlpmPackage : public Package {
public:
    /**
     * Construct an AlpmPackage wrapper.
     * @param ptr PamacAlpmPackage pointer (ownership is shared via ref)
     */
    explicit AlpmPackage(PamacAlpmPackage* ptr)
        : Package(PAMAC_PACKAGE(ptr))
    {
    }

    ~AlpmPackage() override = default;

    // Non-copyable but movable
    AlpmPackage(const AlpmPackage&) = delete;
    AlpmPackage& operator=(const AlpmPackage&) = delete;
    AlpmPackage(AlpmPackage&&) noexcept = default;
    AlpmPackage& operator=(AlpmPackage&&) noexcept = default;

    // ========================================================================
    // ALPM-specific string properties
    // ========================================================================

    /// Package maintainer/packager
    PAMAC_CPP_OPTIONAL_STRING_PROPERTY_RO(packager, "packager")

    /// Installation reason ("explicit" or "dependency")
    PAMAC_CPP_OPTIONAL_STRING_PROPERTY_RO(reason, "reason")

    // ========================================================================
    // DateTime properties
    // ========================================================================

    /// Package build date
    PAMAC_CPP_DATETIME_PROPERTY_RO(build_date, "build-date")

    // ========================================================================
    // Dependency arrays
    // ========================================================================

    /// Package groups this package belongs to
    PAMAC_CPP_STRINGLIST_PROPERTY_RO(groups, "groups")

    /// Runtime dependencies
    PAMAC_CPP_STRINGLIST_PROPERTY_RO(depends, "depends")

    /// Optional dependencies
    PAMAC_CPP_STRINGLIST_PROPERTY_RO(optdepends, "optdepends")

    /// Packages this provides (virtual packages)
    PAMAC_CPP_STRINGLIST_PROPERTY_RO(provides, "provides")

    /// Packages this replaces
    PAMAC_CPP_STRINGLIST_PROPERTY_RO(replaces, "replaces")

    /// Packages this conflicts with
    PAMAC_CPP_STRINGLIST_PROPERTY_RO(conflicts, "conflicts")

    // ========================================================================
    // Reverse dependency arrays
    // ========================================================================

    /// Packages that depend on this package
    PAMAC_CPP_STRINGLIST_PROPERTY_RO(requiredby, "requiredby")

    /// Packages that optionally depend on this package
    PAMAC_CPP_STRINGLIST_PROPERTY_RO(optionalfor, "optionalfor")

    // ========================================================================
    // Build-related arrays
    // ========================================================================

    /// Make dependencies (build-time only)
    PAMAC_CPP_STRINGLIST_PROPERTY_RO(makedepends, "makedepends")

    /// Check dependencies (test-time only)
    PAMAC_CPP_STRINGLIST_PROPERTY_RO(checkdepends, "checkdepends")

    // ========================================================================
    // Other arrays
    // ========================================================================

    /// Backup files (files preserved during upgrade)
    PAMAC_CPP_STRINGLIST_PROPERTY_RO(backups, "backups")

    /// Package validation methods used
    PAMAC_CPP_STRINGLIST_PROPERTY_RO(validations, "validations")

    // ========================================================================
    // File listing methods
    // ========================================================================

    /**
     * Get list of files owned by this package (synchronous).
     * This may be slow for packages with many files.
     * @return List of file paths
     */
    [[nodiscard]] std::vector<std::string> get_files() const
    {
        auto* arr = pamac_alpm_package_get_files(alpm_c_ptr());
        return utils::to_vec(arr);
    }

    /**
     * Get list of files owned by this package (asynchronous).
     * @return Awaitable that resolves to list of file paths
     */
    [[nodiscard]] auto get_files_async() const
    {
        return GAsyncAwaitable<std::vector<std::string>>(
            [ptr = alpm_c_ptr()](GAsyncReadyCallback cb, gpointer data) {
                pamac_alpm_package_get_files_async(ptr, cb, data);
            },
            [ptr = alpm_c_ptr()](GAsyncResult* res) {
                return utils::to_vec(pamac_alpm_package_get_files_finish(ptr, res));
            });
    }

    // ========================================================================
    // Utility methods
    // ========================================================================

    /**
     * Check if this package was explicitly installed.
     * @return true if reason is "explicit"
     */
    [[nodiscard]] bool is_explicit() const
    {
        auto r = reason();
        return r.has_value() && r.value() == "explicit";
    }

    /**
     * Check if this package was installed as a dependency.
     * @return true if reason is "dependency"
     */
    [[nodiscard]] bool is_dependency() const
    {
        auto r = reason();
        return r.has_value() && r.value() == "dependency";
    }

    /**
     * Access raw C pointer for interop with C API.
     * @return Raw PamacAlpmPackage pointer (not owning)
     */
    [[nodiscard]] PamacAlpmPackage* alpm_c_ptr() const noexcept
    {
        return reinterpret_cast<PamacAlpmPackage*>(m_ptr.get());
    }

    // ========================================================================
    // Factory method
    // ========================================================================

    /**
     * Create an AlpmPackage from a PamacAlpmPackage pointer.
     * @param ptr Raw pointer (will be ref'd internally)
     * @return shared_ptr to AlpmPackage
     */
    [[nodiscard]] static AlpmPackagePtr create(PamacAlpmPackage* ptr)
    {
        if (!ptr) {
            return nullptr;
        }
        return std::make_shared<AlpmPackage>(ptr);
    }
};

} // namespace pamac
