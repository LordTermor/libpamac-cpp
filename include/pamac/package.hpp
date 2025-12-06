// Copyright 2025 agrinev.
// SPDX-License-Identifier: GPL-3.0-only

/*
 * Package class - Abstract base class for all package types.
 * Wraps PamacPackage with modern C++ interface and property macros.
 */

#pragma once

#include "pamac/internal/glib_utils.hpp"
#include "pamac/internal/macros.hpp"
#include "pamac/types.hpp"

#include <pamac.h>

#include <memory>
#include <optional>
#include <string>

namespace pamac {

/**
 * Abstract base class for all package types.
 * 
 * Wraps PamacPackage GObject and provides type-safe C++ access to
 * common package properties like name, version, description, etc.
 * 
 * This class cannot be instantiated directly - use AlpmPackage or
 * derived classes instead.
 */
class Package {
protected:
    std::shared_ptr<PamacPackage> m_ptr;

    /**
     * Protected constructor - only derived classes can instantiate.
     * @param ptr PamacPackage pointer (ownership is shared via ref)
     */
    explicit Package(PamacPackage* ptr)
        : m_ptr(utils::make_gobject_ptr(ptr))
    {
    }

public:
    virtual ~Package() = default;

    // Non-copyable but movable
    Package(const Package&) = delete;
    Package& operator=(const Package&) = delete;
    Package(Package&&) noexcept = default;
    Package& operator=(Package&&) noexcept = default;

    // ========================================================================
    // Core properties (always present)
    // ========================================================================

    /// Package name (e.g., "firefox")
    PAMAC_CPP_STRING_PROPERTY_RO(name, "name")

    /// Package version (e.g., "120.0-1")
    PAMAC_CPP_STRING_PROPERTY_RO(version, "version")

    /// Unique package identifier
    PAMAC_CPP_STRING_PROPERTY_RO(id, "id")

    // ========================================================================
    // Optional string properties
    // ========================================================================

    /// Package description
    PAMAC_CPP_OPTIONAL_STRING_PROPERTY_RO(desc, "desc")

    /// Long description (may be same as desc)
    PAMAC_CPP_OPTIONAL_STRING_PROPERTY_RO(long_desc, "long-desc")

    /// Repository name (e.g., "extra", "core")
    PAMAC_CPP_OPTIONAL_STRING_PROPERTY_RO(repo, "repo")

    /// Upstream URL
    PAMAC_CPP_OPTIONAL_STRING_PROPERTY_RO(url, "url")

    /// License string
    PAMAC_CPP_OPTIONAL_STRING_PROPERTY_RO(license, "license")

    /// Currently installed version (if installed)
    PAMAC_CPP_OPTIONAL_STRING_PROPERTY_RO(installed_version, "installed-version")

    // ========================================================================
    // Size properties
    // ========================================================================

    /// Download size in bytes
    PAMAC_CPP_NUMERIC_PROPERTY_RO(uint64_t, download_size, guint64, "download-size")

    /// Installed size in bytes
    PAMAC_CPP_NUMERIC_PROPERTY_RO(uint64_t, installed_size, guint64, "installed-size")

    // ========================================================================
    // AppStream integration properties
    // ========================================================================

    /// AppStream application ID
    PAMAC_CPP_OPTIONAL_STRING_PROPERTY_RO(app_id, "app-id")

    /// AppStream application name (human-readable)
    PAMAC_CPP_OPTIONAL_STRING_PROPERTY_RO(app_name, "app-name")

    /// Application icon name or path
    PAMAC_CPP_OPTIONAL_STRING_PROPERTY_RO(icon, "icon")

    /// Desktop file launchable ID
    PAMAC_CPP_OPTIONAL_STRING_PROPERTY_RO(launchable, "launchable")

    // ========================================================================
    // DateTime properties
    // ========================================================================

    /// Installation date (nullopt if not installed)
    PAMAC_CPP_DATETIME_PROPERTY_RO(install_date, "install-date")

    // ========================================================================
    // Array properties
    // ========================================================================

    /// Screenshot URLs
    PAMAC_CPP_STRINGLIST_PROPERTY_RO(screenshots, "screenshots")

    // ========================================================================
    // Utility methods
    // ========================================================================

    /**
     * Check if this package is currently installed.
     * @return true if installed_version is present
     */
    [[nodiscard]] bool is_installed() const
    {
        return installed_version().has_value();
    }

    /**
     * Access raw C pointer for interop with C API.
     * @return Raw PamacPackage pointer (not owning)
     */
    [[nodiscard]] PamacPackage* c_ptr() const noexcept
    {
        return m_ptr.get();
    }

    // ========================================================================
    // Factory method
    // ========================================================================

    /**
     * Create a Package from a PamacPackage pointer.
     * Note: This creates a base Package, not a derived type.
     * For AlpmPackage, use AlpmPackage::create instead.
     * @param ptr Raw pointer (will be ref'd internally)
     * @return shared_ptr to Package
     */
    [[nodiscard]] static PackagePtr create(PamacPackage* ptr)
    {
        if (!ptr) {
            return nullptr;
        }
        // Note: Can't use std::make_shared with protected constructor
        // We need to use new and shared_ptr constructor
        struct PackageAccessor : public Package {
            explicit PackageAccessor(PamacPackage* p) : Package(p) {}
        };
        return std::make_shared<PackageAccessor>(ptr);
    }
};

} // namespace pamac
