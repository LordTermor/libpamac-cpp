// Copyright 2025 agrinev.
// SPDX-License-Identifier: GPL-3.0-only

/*
 * Database class - Singleton wrapper for PamacDatabase.
 * Provides access to package database queries.
 */

#pragma once

#include "pamac/alpm_package.hpp"
#include "pamac/awaitable.hpp"
#include "pamac/config.hpp"
#include "pamac/internal/glib_utils.hpp"
#include "pamac/internal/macros.hpp"
#include "pamac/updates.hpp"

#include <cstdio>
#include <pamac.h>

#include <expected>
#include <functional>
#include <memory>
#include <optional>
#include <print>
#include <string>
#include <unordered_map>
#include <vector>

namespace pamac {

/**
 * Database initialization/access status.
 */
enum class DatabaseStatus {
    Ok,
    NotInitialized,
    AlreadyInitialized
};

/**
 * Singleton wrapper for PamacDatabase.
 * 
 * Provides access to package queries, search operations, and update checks.
 * 
 * Usage:
 *   Database::initialize("/etc/pamac.conf");  // Call once at startup
 *   auto result = Database::instance();
 *   if (result) {
 *       auto& db = result.value();
 *       auto pkg = db.get_pkg("firefox");
 *   }
 */
class Database {
    inline static std::string s_conf_path;
    inline static bool s_initialized = false;

    std::shared_ptr<PamacDatabase> m_ptr;

    // Private constructor - use initialize() + instance()
    explicit Database(const Config& config)
        : m_ptr(utils::wrap_gobject_ptr(pamac_database_new(config.c_ptr())))
    {
    }

public:
    /**
     * Initialize the singleton with a config file path.
     * This will also initialize Config singleton if not already done.
     * Must be called once before instance().
     * @param conf_path Path to pamac.conf (typically "/etc/pamac.conf")
     */
    static DatabaseStatus initialize(const std::string& conf_path)
    {
        if (s_initialized) {
            return DatabaseStatus::AlreadyInitialized;
        }
        
        // Initialize Config if needed
        if (!Config::is_initialized()) {
            auto config_status = Config::initialize(conf_path);
            if (config_status != ConfigStatus::Ok) {
                return DatabaseStatus::NotInitialized;
            }
        }
        
        s_conf_path = conf_path;
        s_initialized = true;
        return DatabaseStatus::Ok;
    }

    /**
     * Initialize the singleton with an existing Config reference.
     * Must be called once before instance().
     */
    static DatabaseStatus initialize([[maybe_unused]] const Config& config)
    {
        if (s_initialized) {
            return DatabaseStatus::AlreadyInitialized;
        }
        // Config is already initialized if we have a reference
        s_initialized = true;
        return DatabaseStatus::Ok;
    }

    /**
     * Get the singleton instance.
     */
    static std::expected<std::reference_wrapper<Database>, DatabaseStatus> instance()
    {
        if (!s_initialized) {
            std::println(stderr, "Database::instance() called before initialize()");
            return std::unexpected(DatabaseStatus::NotInitialized);
        }
        
        auto config_result = Config::instance();
        if (!config_result) {
            return std::unexpected(DatabaseStatus::NotInitialized);
        }
        
        static Database s_instance(config_result.value());
        return std::ref(s_instance);
    }

    /**
     * Check if the database has been initialized.
     */
    static bool is_initialized() noexcept { return s_initialized; }

    // Non-copyable and non-movable (singleton)
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    Database(Database&&) = delete;
    Database& operator=(Database&&) = delete;

    // ========================================================================
    // Single package queries
    // ========================================================================

    PAMAC_CPP_PKG_GETTER(get_pkg, pamac_database_get_pkg)
    PAMAC_CPP_PKG_GETTER(get_installed_pkg, pamac_database_get_installed_pkg)
    PAMAC_CPP_PKG_GETTER(get_sync_pkg, pamac_database_get_sync_pkg)
    PAMAC_CPP_PKG_GETTER(get_installed_satisfier, pamac_database_get_installed_satisfier)
    PAMAC_CPP_PKG_GETTER(get_sync_satisfier, pamac_database_get_sync_satisfier)

    // ========================================================================
    // Package list queries
    // ========================================================================

    PAMAC_CPP_PKGS_GETTER(get_installed_pkgs, pamac_database_get_installed_pkgs)
    PAMAC_CPP_PKGS_GETTER(get_explicitly_installed_pkgs, pamac_database_get_explicitly_installed_pkgs)
    PAMAC_CPP_PKGS_GETTER(get_orphans, pamac_database_get_orphans)
    PAMAC_CPP_PKGS_GETTER(get_foreign_pkgs, pamac_database_get_foreign_pkgs)
    
    PAMAC_CPP_PKGS_GETTER_ARG(get_repo_pkgs, pamac_database_get_repo_pkgs)
    PAMAC_CPP_PKGS_GETTER_ARG(get_group_pkgs, pamac_database_get_group_pkgs)
    PAMAC_CPP_PKGS_GETTER_ARG(get_installed_pkgs_by_glob, pamac_database_get_installed_pkgs_by_glob)
    PAMAC_CPP_PKGS_GETTER_ARG(get_sync_pkgs_by_glob, pamac_database_get_sync_pkgs_by_glob)

    // ========================================================================
    // Search operations
    // ========================================================================

    PAMAC_CPP_PKGS_GETTER_ARG(search_pkgs, pamac_database_search_pkgs)
    PAMAC_CPP_PKGS_GETTER_ARG(search_installed_pkgs, pamac_database_search_installed_pkgs)
    PAMAC_CPP_PKGS_GETTER_ARG(search_repos_pkgs, pamac_database_search_repos_pkgs)

    // ========================================================================
    // Status checks
    // ========================================================================

    PAMAC_CPP_BOOL_CHECKER(has_installed_satisfier, pamac_database_has_installed_satisfier)
    PAMAC_CPP_BOOL_CHECKER(has_sync_satisfier, pamac_database_has_sync_satisfier)
    PAMAC_CPP_BOOL_CHECKER(is_installed_pkg, pamac_database_is_installed_pkg)
    PAMAC_CPP_BOOL_CHECKER(is_sync_pkg, pamac_database_is_sync_pkg)
    PAMAC_CPP_BOOL_CHECKER(should_hold, pamac_database_should_hold)

    [[nodiscard]] bool need_refresh() const
    {
        return pamac_database_need_refresh(m_ptr.get()) != FALSE;
    }

    // ========================================================================
    // Repository/Group information
    // ========================================================================

    [[nodiscard]] std::vector<std::string> get_repos_names() const
    {
        return utils::to_vec(pamac_database_get_repos_names(m_ptr.get()));
    }

    [[nodiscard]] std::vector<std::string> get_groups_names() const
    {
        return utils::to_vec(pamac_database_get_groups_names(m_ptr.get()));
    }

    [[nodiscard]] std::vector<std::string> get_categories_names() const
    {
        return utils::to_vec(pamac_database_get_categories_names(m_ptr.get()));
    }

    // ========================================================================
    // Updates
    // ========================================================================

    [[nodiscard]] Updates get_updates() const
    {
        return Updates(pamac_database_get_updates(m_ptr.get()));
    }

    [[nodiscard]] auto get_updates_async()
    {
        return GAsyncAwaitable<Updates>(
            [ptr = m_ptr.get()](GAsyncReadyCallback cb, gpointer data) {
                pamac_database_get_updates_async(ptr, cb, data);
            },
            [ptr = m_ptr.get()](GAsyncResult* res) {
                return Updates(pamac_database_get_updates_finish(ptr, res));
            });
    }

    [[nodiscard]] std::optional<time_point> get_last_refresh_time() const
    {
        return utils::to_optional_chrono(pamac_database_get_last_refresh_time(m_ptr.get()));
    }

    /**
     * Refresh temporary files database.
     * Used after package operations to update file database information.
     */
    void refresh_tmp_files_dbs()
    {
        pamac_database_refresh_tmp_files_dbs(m_ptr.get());
    }

    [[nodiscard]] auto refresh_tmp_files_dbs_async()
    {
        return GAsyncAwaitable<void>(
            [ptr = m_ptr.get()](GAsyncReadyCallback cb, gpointer data) {
                pamac_database_refresh_tmp_files_dbs_async(ptr, cb, data);
            },
            [](GAsyncResult*) {
                // void return
            });
    }

    // ========================================================================
    // Async package list queries
    // ========================================================================

    PAMAC_CPP_DB_ASYNC_PKGS(get_installed_pkgs,
                           pamac_database_get_installed_pkgs_async,
                           pamac_database_get_installed_pkgs_finish)

    PAMAC_CPP_DB_ASYNC_PKGS(get_explicitly_installed_pkgs,
                           pamac_database_get_explicitly_installed_pkgs_async,
                           pamac_database_get_explicitly_installed_pkgs_finish)

    PAMAC_CPP_DB_ASYNC_PKGS(get_orphans,
                           pamac_database_get_orphans_async,
                           pamac_database_get_orphans_finish)

    PAMAC_CPP_DB_ASYNC_PKGS(get_foreign_pkgs,
                           pamac_database_get_foreign_pkgs_async,
                           pamac_database_get_foreign_pkgs_finish)

    PAMAC_CPP_DB_ASYNC_PKGS(get_installed_apps,
                           pamac_database_get_installed_apps_async,
                           pamac_database_get_installed_apps_finish)

    PAMAC_CPP_DB_ASYNC_PKGS_ARG(get_repo_pkgs,
                               pamac_database_get_repo_pkgs_async,
                               pamac_database_get_repo_pkgs_finish)

    PAMAC_CPP_DB_ASYNC_PKGS_ARG(get_group_pkgs,
                               pamac_database_get_group_pkgs_async,
                               pamac_database_get_group_pkgs_finish)

    PAMAC_CPP_DB_ASYNC_PKGS_ARG(get_category_pkgs,
                               pamac_database_get_category_pkgs_async,
                               pamac_database_get_category_pkgs_finish)

    // ========================================================================
    // Async search operations
    // ========================================================================

    PAMAC_CPP_DB_ASYNC_PKGS_ARG(search_pkgs,
                               pamac_database_search_pkgs_async,
                               pamac_database_search_pkgs_finish)

    PAMAC_CPP_DB_ASYNC_PKGS_ARG(search_installed_pkgs,
                               pamac_database_search_installed_pkgs_async,
                               pamac_database_search_installed_pkgs_finish)

    PAMAC_CPP_DB_ASYNC_PKGS_ARG(search_repos_pkgs,
                               pamac_database_search_repos_pkgs_async,
                               pamac_database_search_repos_pkgs_finish)

    // ========================================================================
    // File search
    // ========================================================================

    [[nodiscard]] std::unordered_map<std::string, std::vector<std::string>>
    search_files(const std::vector<std::string>& files) const
    {
        auto* arr = g_ptr_array_new();
        for (const auto& f : files) {
            g_ptr_array_add(arr, const_cast<gchar*>(f.c_str()));
        }

        GHashTable* result = pamac_database_search_files(m_ptr.get(), arr);
        g_ptr_array_unref(arr);

        std::unordered_map<std::string, std::vector<std::string>> map;
        if (!result) return map;

        GHashTableIter iter;
        gpointer key, value;
        g_hash_table_iter_init(&iter, result);
        while (g_hash_table_iter_next(&iter, &key, &value)) {
            if (key && value) {
                map[static_cast<const char*>(key)] = 
                    utils::to_vec(static_cast<GPtrArray*>(value));
            }
        }
        return map;
    }

    // ========================================================================
    // Utility
    // ========================================================================

    [[nodiscard]] std::string get_alpm_dep_name(const std::string& dep_string) const
    {
        const char* name = pamac_database_get_alpm_dep_name(m_ptr.get(), dep_string.c_str());
        return name ? std::string(name) : std::string{};
    }

    // ========================================================================
    // Async mirrors operations
    // ========================================================================

    [[nodiscard]] auto get_mirrors_countries_async()
    {
        return GAsyncAwaitable<std::vector<std::string>>(
            [ptr = m_ptr.get()](GAsyncReadyCallback cb, gpointer data) {
                pamac_database_get_mirrors_countries_async(ptr, cb, data);
            },
            [ptr = m_ptr.get()](GAsyncResult* res) {
                return utils::to_vec(pamac_database_get_mirrors_countries_finish(ptr, res));
            });
    }

    [[nodiscard]] auto get_mirrors_choosen_country_async()
    {
        return GAsyncAwaitable<std::string>(
            [ptr = m_ptr.get()](GAsyncReadyCallback cb, gpointer data) {
                pamac_database_get_mirrors_choosen_country_async(ptr, cb, data);
            },
            [ptr = m_ptr.get()](GAsyncResult* res) {
                const char* country = pamac_database_get_mirrors_choosen_country_finish(ptr, res);
                return country ? std::string(country) : std::string{};
            });
    }

    [[nodiscard]] PamacDatabase* c_ptr() const noexcept { return m_ptr.get(); }
};

} // namespace pamac
