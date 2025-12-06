// Copyright 2025 agrinev.
// SPDX-License-Identifier: GPL-3.0-only

/*
 * Config class - Singleton wrapper for PamacConfig.
 * Provides access to pamac configuration settings.
 */

#pragma once

#include "pamac/internal/glib_utils.hpp"
#include "pamac/internal/macros.hpp"

#include <pamac.h>

#include <expected>
#include <functional>
#include <memory>
#include <source_location>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <print>

namespace pamac {

/**
 * Config initialization/access status.
 */
enum class ConfigStatus {
    Ok,
    NotInitialized,
    AlreadyInitialized
};

/**
 * Singleton configuration wrapper for libpamac.
 * 
 * Provides access to pamac.conf settings including package manager options,
 * AUR/Flatpak/Snap support flags, and ignore lists.
 * 
 * Usage:
 *   Config::initialize("/etc/pamac.conf");  // Call once at startup
 *   auto result = Config::instance();
 *   if (result) {
 *       auto& cfg = result.value();
 *       bool aur = cfg.enable_aur();
 *   }
 */
class Config {
    inline static std::string s_conf_path;
    inline static bool s_initialized = false;

    std::shared_ptr<PamacConfig> m_ptr;

    // Private constructor - use initialize() + instance()
    explicit Config(const std::string& conf_path)
        : m_ptr(utils::wrap_gobject_ptr(pamac_config_new(conf_path.c_str())))
    {
        std::println("Loaded config from: {}", conf_path);
    }

    explicit Config(PamacConfig* ptr)
        : m_ptr(utils::make_gobject_ptr(ptr))
    {
    }

public:
    /**
     * Initialize the singleton with a configuration file path.
     * Must be called once before instance().
     * @param conf_path Path to pamac.conf (typically "/etc/pamac.conf")
     */
    static ConfigStatus initialize(const std::string& conf_path)
    {
        if (s_initialized) {
            return ConfigStatus::AlreadyInitialized;
        }
        s_conf_path = conf_path;
        s_initialized = true;
        return ConfigStatus::Ok;
    }

    /**
     * Get the singleton instance.
     */
    static std::expected<std::reference_wrapper<Config>, ConfigStatus> instance()
    {
        if (!s_initialized) {
            std::println(stderr, "Config::instance() called before initialize()");
            return std::unexpected(ConfigStatus::NotInitialized);
        }
        static Config s_instance(s_conf_path);
        return std::ref(s_instance);
    }

    /**
     * Check if the config has been initialized.
     */
    static bool is_initialized() noexcept { return s_initialized; }

    // Non-copyable and non-movable (singleton)
    Config(const Config&) = delete;
    Config& operator=(const Config&) = delete;
    Config(Config&&) = delete;
    Config& operator=(Config&&) = delete;

    // ========================================================================
    // Read-only string properties
    // ========================================================================

    /// Path to the configuration file
    PAMAC_CPP_STRING_PROPERTY_RO(conf_path, "conf-path")

    /// Path to the package database
    PAMAC_CPP_STRING_PROPERTY_RO(db_path, "db-path")

    /// AUR build directory
    PAMAC_CPP_STRING_PROPERTY_RO(aur_build_dir, "aur-build-dir")

    // ========================================================================
    // Read-write string properties
    // ========================================================================

    void set_aur_build_dir(const std::string& val)
    {
        g_object_set(m_ptr.get(), "aur-build-dir", val.c_str(), nullptr);
    }

    // ========================================================================
    // Read-only boolean properties (support flags)
    // ========================================================================

    PAMAC_CPP_BOOL_PROPERTY_RO(support_appstream, "support-appstream")
    PAMAC_CPP_BOOL_PROPERTY_RO(support_aur, "support-aur")
    PAMAC_CPP_BOOL_PROPERTY_RO(support_flatpak, "support-flatpak")
    PAMAC_CPP_BOOL_PROPERTY_RO(support_snap, "support-snap")

    // ========================================================================
    // Read-write boolean properties
    // ========================================================================

    PAMAC_CPP_BOOL_PROPERTY_RW(recurse, "recurse")
    PAMAC_CPP_BOOL_PROPERTY_RW(keep_built_pkgs, "keep-built-pkgs")
    PAMAC_CPP_BOOL_PROPERTY_RW(check_aur_updates, "check-aur-updates")
    PAMAC_CPP_BOOL_PROPERTY_RW(check_aur_vcs_updates, "check-aur-vcs-updates")
    PAMAC_CPP_BOOL_PROPERTY_RW(check_flatpak_updates, "check-flatpak-updates")
    PAMAC_CPP_BOOL_PROPERTY_RW(checkspace, "checkspace")
    PAMAC_CPP_BOOL_PROPERTY_RW(clean_rm_only_uninstalled, "clean-rm-only-uninstalled")
    PAMAC_CPP_BOOL_PROPERTY_RW(download_updates, "download-updates")
    PAMAC_CPP_BOOL_PROPERTY_RW(enable_appstream, "enable-appstream")
    PAMAC_CPP_BOOL_PROPERTY_RW(enable_aur, "enable-aur")
    PAMAC_CPP_BOOL_PROPERTY_RW(enable_downgrade, "enable-downgrade")
    PAMAC_CPP_BOOL_PROPERTY_RW(enable_flatpak, "enable-flatpak")
    PAMAC_CPP_BOOL_PROPERTY_RW(enable_snap, "enable-snap")
    PAMAC_CPP_BOOL_PROPERTY_RW(no_update_hide_icon, "no-update-hide-icon")
    PAMAC_CPP_BOOL_PROPERTY_RW(offline_upgrade, "offline-upgrade")
    PAMAC_CPP_BOOL_PROPERTY_RW(simple_install, "simple-install")

    // ========================================================================
    // Read-write numeric properties
    // ========================================================================

    PAMAC_CPP_NUMERIC_PROPERTY_RW(uint64_t, refresh_period, guint64, "refresh-period")
    PAMAC_CPP_NUMERIC_PROPERTY_RW(uint64_t, max_parallel_downloads, guint64, "max-parallel-downloads")
    PAMAC_CPP_NUMERIC_PROPERTY_RW(uint64_t, clean_keep_num_pkgs, guint64, "clean-keep-num-pkgs")

    // ========================================================================
    // Complex properties
    // ========================================================================

    /**
     * Get the set of ignored packages.
     * @return Set of package names to ignore during updates
     */
    [[nodiscard]] std::unordered_set<std::string> ignorepkgs() const
    {
        // GGenericSet is a typedef for GHashTable
        GHashTable* set = nullptr;
        g_object_get(m_ptr.get(), "ignorepkgs", &set, nullptr);
        return utils::to_stl<std::unordered_set<std::string>>(set);
    }

    /**
     * Get environment variables for package building.
     * @return Map of environment variable names to values
     */
    [[nodiscard]] std::unordered_map<std::string, std::string> environment_variables() const
    {
        GHashTable* table = nullptr;
        g_object_get(m_ptr.get(), "environment-variables", &table, nullptr);
        return utils::to_stl<std::unordered_map<std::string, std::string>>(table);
    }

    // ========================================================================
    // Methods
    // ========================================================================

    /**
     * Reload configuration from disk.
     */
    void reload()
    {
        pamac_config_reload(m_ptr.get());
    }

    /**
     * Save configuration to disk.
     */
    void save()
    {
        pamac_config_save(m_ptr.get());
    }

    /**
     * Add a package to the ignore list.
     * @param name Package name to ignore
     */
    void add_ignorepkg(const std::string& name)
    {
        pamac_config_add_ignorepkg(m_ptr.get(), name.c_str());
    }

    /**
     * Remove a package from the ignore list.
     * @param name Package name to remove from ignore list
     */
    void remove_ignorepkg(const std::string& name)
    {
        pamac_config_remove_ignorepkg(m_ptr.get(), name.c_str());
    }

    // ========================================================================
    // Raw pointer access
    // ========================================================================

    /**
     * Access raw C pointer for interop with C API.
     * @return Raw PamacConfig pointer (not owning)
     */
    [[nodiscard]] PamacConfig* c_ptr() const noexcept
    {
        return m_ptr.get();
    }
};

} // namespace pamac
