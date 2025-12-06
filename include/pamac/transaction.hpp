// Copyright 2025 agrinev.
// SPDX-License-Identifier: GPL-3.0-only

/*
 * Transaction class - wrapper for PamacTransaction with libsigc++ signals.
 * Provides package management operations with async support.
 */

#pragma once

#include "pamac/awaitable.hpp"
#include "pamac/database.hpp"
#include "pamac/internal/glib_utils.hpp"
#include "pamac/internal/macros.hpp"
#include "pamac/internal/signals.hpp"
#include "pamac/transaction_summary.hpp"

#include <pamac.h>

#include <memory>
#include <string>
#include <vector>

namespace pamac {

// Forward declaration
class FlatpakPackage;
class SnapPackage;

/**
 * Transaction wrapper with libsigc++ signals.
 * 
 * Provides high-level package management operations:
 * - Install/remove/upgrade packages
 * - Build packages from AUR
 * - Refresh databases
 * - Clean cache
 * - Manage Flatpak/Snap packages
 * 
 * All signals use libsigc++ for type-safe callback handling.
 * 
 * Usage:
 *   Transaction txn(db);
 *   txn.signal_emit_action.connect([](const std::string& action) {
 *       fmt::print("Action: {}\n", action);
 *   });
 *   txn.add_pkg_to_install("firefox");
 *   co_await txn.run_async();
 */
class Transaction : public signals::SignalHost<Transaction> {
    std::shared_ptr<PamacTransaction> m_ptr;

public:
    // ========================================================================
    // Public signals - connect directly via: txn.signal_emit_action.connect(...)
    // ========================================================================
    
    Signal<const std::string&> signal_emit_action{this, "emit-action"};
    Signal<const std::string&, const std::string&, double> signal_emit_action_progress{this, "emit-action-progress"};
    Signal<const std::string&, const std::string&, double> signal_emit_download_progress{this, "emit-download-progress"};
    Signal<const std::string&, const std::vector<std::string>&> signal_emit_error{this, "emit-error"};
    Signal<const std::string&, const std::string&, const std::string&, double> signal_emit_hook_progress{this, "emit-hook-progress"};
    Signal<const std::string&> signal_emit_script_output{this, "emit-script-output"};
    Signal<const std::string&> signal_emit_warning{this, "emit-warning"};
    Signal<bool> signal_important_details_output{this, "important-details-outpout"};
    Signal<> signal_start_building{this, "start-building"};
    Signal<> signal_start_downloading{this, "start-downloading"};
    Signal<> signal_start_preparing{this, "start-preparing"};
    Signal<> signal_start_waiting{this, "start-waiting"};
    Signal<> signal_stop_building{this, "stop-building"};
    Signal<> signal_stop_downloading{this, "stop-downloading"};
    Signal<> signal_stop_preparing{this, "stop-preparing"};
    Signal<> signal_stop_waiting{this, "stop-waiting"};

    /**
     * Construct a Transaction for the given database.
     */
    explicit Transaction(const Database& database)
        : m_ptr(utils::wrap_gobject_ptr(pamac_transaction_new(database.c_ptr())))
    {
        connect_all_signals(m_ptr.get());
    }

    ~Transaction() = default;

    // Non-copyable (unique ownership of signal connections)
    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;

    // Movable
    Transaction(Transaction&&) noexcept = default;
    Transaction& operator=(Transaction&&) noexcept = default;

    // ========================================================================
    // Properties
    // ========================================================================

    PAMAC_CPP_BOOL_PROPERTY_RW(cascade, "cascade")
    PAMAC_CPP_BOOL_PROPERTY_RW(download_only, "download-only")
    PAMAC_CPP_BOOL_PROPERTY_RW(dry_run, "dry-run")
    PAMAC_CPP_BOOL_PROPERTY_RW(install_as_dep, "install-as-dep")
    PAMAC_CPP_BOOL_PROPERTY_RW(install_as_explicit, "install-as-explicit")
    PAMAC_CPP_BOOL_PROPERTY_RW(install_if_needed, "install-if-needed")
    PAMAC_CPP_BOOL_PROPERTY_RW(keep_config_files, "keep-config-files")
    PAMAC_CPP_BOOL_PROPERTY_RW(no_refresh, "no-refresh")
    PAMAC_CPP_BOOL_PROPERTY_RW(remove_if_unneeded, "remove-if-unneeded")

    // ========================================================================
    // Package operations
    // ========================================================================

    PAMAC_CPP_VOID_METHOD_STRING(add_pkg_to_install, pamac_transaction_add_pkg_to_install)
    PAMAC_CPP_VOID_METHOD_STRING(add_pkg_to_remove, pamac_transaction_add_pkg_to_remove)
    PAMAC_CPP_VOID_METHOD_STRING(add_path_to_load, pamac_transaction_add_path_to_load)
    PAMAC_CPP_VOID_METHOD_STRING(add_temporary_ignore_pkg, pamac_transaction_add_temporary_ignore_pkg)
    PAMAC_CPP_VOID_METHOD_STRING(add_overwrite_file, pamac_transaction_add_overwrite_file)

    void add_pkg_to_build(const std::string& name, bool clone_build_files = true, 
                         bool clone_deps_build_files = false)
    {
        pamac_transaction_add_pkg_to_build(m_ptr.get(), name.c_str(), 
                                          clone_build_files ? TRUE : FALSE,
                                          clone_deps_build_files ? TRUE : FALSE);
    }

    void add_pkg_to_mark_as_dep(const std::string& name)
    {
        pamac_transaction_add_pkg_to_mark_as_dep(m_ptr.get(), name.c_str());
    }

    void add_pkgs_to_upgrade(bool force_refresh = false)
    {
        pamac_transaction_add_pkgs_to_upgrade(m_ptr.get(), force_refresh ? TRUE : FALSE);
    }

    // ========================================================================
    // Transaction execution
    // ========================================================================

    PAMAC_CPP_VOID_METHOD(cancel, pamac_transaction_cancel)
    PAMAC_CPP_ASYNC_BOOL(run, pamac_transaction_run)

    // ========================================================================
    // Database operations
    // ========================================================================

    PAMAC_CPP_ASYNC_BOOL(refresh_dbs, pamac_transaction_refresh_dbs)
    PAMAC_CPP_ASYNC_BOOL(refresh_files_dbs, pamac_transaction_refresh_files_dbs)
    PAMAC_CPP_ASYNC_BOOL(download_updates, pamac_transaction_download_updates)

    /**
     * Check databases asynchronously.
     * Note: pamac_transaction_check_dbs uses non-standard naming (no _async suffix).
     */
    [[nodiscard]] auto check_dbs_async()
    {
        return GAsyncAwaitable<void>(
            [ptr = m_ptr.get()](GAsyncReadyCallback cb, gpointer data) {
                pamac_transaction_check_dbs(ptr, cb, data);
            },
            [ptr = m_ptr.get()](GAsyncResult* res) {
                pamac_transaction_check_dbs_finish(ptr, res);
            });
    }

    // ========================================================================
    // Maintenance operations
    // ========================================================================

    PAMAC_CPP_ASYNC_VOID(clean_cache, pamac_transaction_clean_cache)
    PAMAC_CPP_ASYNC_VOID(clean_build_files, pamac_transaction_clean_build_files)

    // ========================================================================
    // Package reason management
    // ========================================================================

    /**
     * Set the install reason for a package.
     * @param pkg_name Package name
     * @param reason Install reason (0 = explicit, 1 = dependency)
     */
    [[nodiscard]] auto set_pkgreason_async(const std::string& pkg_name, uint reason)
    {
        return GAsyncAwaitable<bool>(
            [ptr = m_ptr.get(), pkg_name, reason](GAsyncReadyCallback cb, gpointer data) {
                pamac_transaction_set_pkgreason_async(ptr, pkg_name.c_str(), reason, cb, data);
            },
            [ptr = m_ptr.get()](GAsyncResult* res) {
                return pamac_transaction_set_pkgreason_finish(ptr, res) != FALSE;
            });
    }

    // ========================================================================
    // Snap operations
    // ========================================================================

    PAMAC_CPP_ASYNC_BOOL_2STRING(snap_switch_channel, pamac_transaction_snap_switch_channel)

    // ========================================================================
    // Mirrors management
    // ========================================================================

    PAMAC_CPP_ASYNC_VOID_STRING(generate_mirrors_list, pamac_transaction_generate_mirrors_list)

    // ========================================================================
    // Authorization
    // ========================================================================

    PAMAC_CPP_ASYNC_BOOL(get_authorization, pamac_transaction_get_authorization)
    PAMAC_CPP_VOID_METHOD(remove_authorization, pamac_transaction_remove_authorization)

    // ========================================================================
    // Daemon control
    // ========================================================================

    PAMAC_CPP_VOID_METHOD(quit_daemon, pamac_transaction_quit_daemon)

    // ========================================================================
    // Raw pointer access
    // ========================================================================

    [[nodiscard]] PamacTransaction* c_ptr() const noexcept
    {
        return m_ptr.get();
    }
};

} // namespace pamac
