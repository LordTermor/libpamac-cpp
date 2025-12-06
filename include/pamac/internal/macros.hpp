// Copyright 2025 agrinev.
// SPDX-License-Identifier: GPL-3.0-only

/*
 * Property accessor macros for GObject-based pamac types.
 * Simplifies defining read-only and read-write property accessors.
 */

#pragma once

#include "glib_utils.hpp"

#include <glib-object.h>

#include <optional>
#include <string>
#include <vector>

// ============================================================================
// String properties
// ============================================================================

/**
 * Read-only string property accessor.
 * Returns empty string if property is null.
 */
#define PAMAC_CPP_STRING_PROPERTY_RO(name, prop_name)                          \
    [[nodiscard]] std::string name() const                                     \
    {                                                                          \
        gchar* val = nullptr;                                                  \
        g_object_get(m_ptr.get(), prop_name, &val, nullptr);                   \
        return pamac::utils::to_string(val);                                \
    }

/**
 * Read-only optional string property accessor.
 * Returns std::nullopt if property is null.
 */
#define PAMAC_CPP_OPTIONAL_STRING_PROPERTY_RO(name, prop_name)                 \
    [[nodiscard]] std::optional<std::string> name() const                      \
    {                                                                          \
        gchar* val = nullptr;                                                  \
        g_object_get(m_ptr.get(), prop_name, &val, nullptr);                   \
        if (!val) return std::nullopt;                                         \
        std::string result(val);                                               \
        g_free(val);                                                           \
        return result;                                                         \
    }

// ============================================================================
// Numeric properties
// ============================================================================

/**
 * Read-only numeric property accessor.
 */
#define PAMAC_CPP_NUMERIC_PROPERTY_RO(cpp_type, name, g_type, prop_name)       \
    [[nodiscard]] cpp_type name() const                                        \
    {                                                                          \
        g_type val = 0;                                                        \
        g_object_get(m_ptr.get(), prop_name, &val, nullptr);                   \
        return static_cast<cpp_type>(val);                                     \
    }

/**
 * Read-write numeric property accessor.
 */
#define PAMAC_CPP_NUMERIC_PROPERTY_RW(cpp_type, name, g_type, prop_name)       \
    PAMAC_CPP_NUMERIC_PROPERTY_RO(cpp_type, name, g_type, prop_name)           \
    void set_##name(cpp_type val)                                              \
    {                                                                          \
        g_object_set(m_ptr.get(), prop_name, static_cast<g_type>(val),         \
                     nullptr);                                                 \
    }

// ============================================================================
// Boolean properties
// ============================================================================

/**
 * Read-only boolean property accessor.
 */
#define PAMAC_CPP_BOOL_PROPERTY_RO(name, prop_name)                            \
    [[nodiscard]] bool name() const                                            \
    {                                                                          \
        gboolean val = FALSE;                                                  \
        g_object_get(m_ptr.get(), prop_name, &val, nullptr);                   \
        return val != FALSE;                                                   \
    }

/**
 * Read-write boolean property accessor.
 */
#define PAMAC_CPP_BOOL_PROPERTY_RW(name, prop_name)                            \
    PAMAC_CPP_BOOL_PROPERTY_RO(name, prop_name)                                \
    void set_##name(bool val)                                                  \
    {                                                                          \
        g_object_set(m_ptr.get(), prop_name, val ? TRUE : FALSE, nullptr);     \
    }

// ============================================================================
// DateTime properties
// ============================================================================

/**
 * Read-only datetime property accessor.
 * Returns std::nullopt if property is null or invalid.
 */
#define PAMAC_CPP_DATETIME_PROPERTY_RO(name, prop_name)                        \
    [[nodiscard]] std::optional<pamac::time_point> name() const             \
    {                                                                          \
        GDateTime* val = nullptr;                                              \
        g_object_get(m_ptr.get(), prop_name, &val, nullptr);                   \
        return pamac::utils::to_optional_chrono(val);                       \
    }

// ============================================================================
// String list properties
// ============================================================================

/**
 * Read-only string list property accessor.
 * Returns vector of strings from GPtrArray<char*>.
 */
#define PAMAC_CPP_STRINGLIST_PROPERTY_RO(name, prop_name)                      \
    [[nodiscard]] std::vector<std::string> name() const                        \
    {                                                                          \
        GPtrArray* val = nullptr;                                              \
        g_object_get(m_ptr.get(), prop_name, &val, nullptr);                   \
        return pamac::utils::to_vec<std::string>(val);                      \
    }

// ============================================================================
// Database async macros
// ============================================================================

/**
 * Async package list query without arguments.
 * Generates a method returning GAsyncAwaitable<std::vector<AlpmPackagePtr>>.
 */
#define PAMAC_CPP_DB_ASYNC_PKGS(name, async_fn, finish_fn)                     \
    [[nodiscard]] auto name##_async()                                          \
    {                                                                          \
        return GAsyncAwaitable<std::vector<AlpmPackagePtr>>(                   \
            [ptr = m_ptr.get()](GAsyncReadyCallback cb, gpointer data) {       \
                async_fn(ptr, cb, data);                                       \
            },                                                                 \
            [ptr = m_ptr.get()](GAsyncResult* res) {                           \
                return pamac::utils::to_packages<AlpmPackagePtr>(          \
                    finish_fn(ptr, res),                                       \
                    [](auto* p) { return AlpmPackage::create(static_cast<PamacAlpmPackage*>(p)); }); \
            });                                                                \
    }

/**
 * Async package list query with a string argument.
 * Generates a method returning GAsyncAwaitable<std::vector<AlpmPackagePtr>>.
 */
#define PAMAC_CPP_DB_ASYNC_PKGS_ARG(name, async_fn, finish_fn)                 \
    [[nodiscard]] auto name##_async(const std::string& arg)                    \
    {                                                                          \
        return GAsyncAwaitable<std::vector<AlpmPackagePtr>>(                   \
            [ptr = m_ptr.get(), arg](GAsyncReadyCallback cb, gpointer data) {  \
                async_fn(ptr, arg.c_str(), cb, data);                          \
            },                                                                 \
            [ptr = m_ptr.get()](GAsyncResult* res) {                           \
                return pamac::utils::to_packages<AlpmPackagePtr>(          \
                    finish_fn(ptr, res),                                       \
                    [](auto* p) { return AlpmPackage::create(static_cast<PamacAlpmPackage*>(p)); }); \
            });                                                                \
    }

// ============================================================================
// Generic void method wrappers
// ============================================================================

/**
 * Simple void method with 1 const std::string& argument.
 * Usage: PAMAC_CPP_VOID_METHOD_STRING(add_pkg_to_install, pamac_transaction_add_pkg_to_install)
 */
#define PAMAC_CPP_VOID_METHOD_STRING(name, c_fn)                               \
    void name(const std::string& arg)                                          \
    {                                                                          \
        c_fn(m_ptr.get(), arg.c_str());                                        \
    }

/**
 * Simple void method with no arguments.
 * Usage: PAMAC_CPP_VOID_METHOD(cancel, pamac_transaction_cancel)
 */
#define PAMAC_CPP_VOID_METHOD(name, c_fn)                                      \
    void name()                                                                \
    {                                                                          \
        c_fn(m_ptr.get());                                                     \
    }

// ============================================================================
// Generic async method wrappers
// ============================================================================

/**
 * Async method returning bool with no arguments.
 * Usage: PAMAC_CPP_ASYNC_BOOL(run, pamac_transaction_run)
 */
#define PAMAC_CPP_ASYNC_BOOL(name, c_fn_base)                                  \
    [[nodiscard]] auto name##_async()                                          \
    {                                                                          \
        return GAsyncAwaitable<bool>(                                          \
            [ptr = m_ptr.get()](GAsyncReadyCallback cb, gpointer data) {       \
                c_fn_base##_async(ptr, cb, data);                              \
            },                                                                 \
            [ptr = m_ptr.get()](GAsyncResult* res) {                           \
                return c_fn_base##_finish(ptr, res) != FALSE;                  \
            });                                                                \
    }

/**
 * Async method returning void with no arguments.
 * Usage: PAMAC_CPP_ASYNC_VOID(check_dbs, pamac_transaction_check_dbs)
 */
#define PAMAC_CPP_ASYNC_VOID(name, c_fn_base)                                  \
    [[nodiscard]] auto name##_async()                                          \
    {                                                                          \
        return GAsyncAwaitable<void>(                                          \
            [ptr = m_ptr.get()](GAsyncReadyCallback cb, gpointer data) {       \
                c_fn_base##_async(ptr, cb, data);                              \
            },                                                                 \
            [](GAsyncResult*) {});                                             \
    }

/**
 * Async method returning bool with 1 string argument.
 * Usage: PAMAC_CPP_ASYNC_BOOL_STRING(set_pkgreason, pamac_transaction_set_pkgreason, uint reason)
 */
#define PAMAC_CPP_ASYNC_BOOL_STRING_EXTRA(name, c_fn_base, ...)               \
    [[nodiscard]] auto name##_async(const std::string& arg, ##__VA_ARGS__)     \
    {                                                                          \
        return GAsyncAwaitable<bool>(                                          \
            [ptr = m_ptr.get(), arg, ##__VA_ARGS__](GAsyncReadyCallback cb, gpointer data) { \
                c_fn_base##_async(ptr, arg.c_str(), ##__VA_ARGS__, cb, data); \
            },                                                                 \
            [ptr = m_ptr.get()](GAsyncResult* res) {                           \
                return c_fn_base##_finish(ptr, res) != FALSE;                  \
            });                                                                \
    }

/**
 * Async method returning void with 1 string argument.
 * Usage: PAMAC_CPP_ASYNC_VOID_STRING(generate_mirrors_list, pamac_transaction_generate_mirrors_list)
 */
#define PAMAC_CPP_ASYNC_VOID_STRING(name, c_fn_base)                           \
    [[nodiscard]] auto name##_async(const std::string& arg)                    \
    {                                                                          \
        return GAsyncAwaitable<void>(                                          \
            [ptr = m_ptr.get(), arg](GAsyncReadyCallback cb, gpointer data) {  \
                c_fn_base##_async(ptr, arg.c_str(), cb, data);                 \
            },                                                                 \
            [](GAsyncResult*) {});                                             \
    }

/**
 * Async method returning bool with 2 string arguments.
 * Usage: PAMAC_CPP_ASYNC_BOOL_2STRING(snap_switch_channel, pamac_transaction_snap_switch_channel)
 */
#define PAMAC_CPP_ASYNC_BOOL_2STRING(name, c_fn_base)                          \
    [[nodiscard]] auto name##_async(const std::string& arg1, const std::string& arg2) \
    {                                                                          \
        return GAsyncAwaitable<bool>(                                          \
            [ptr = m_ptr.get(), arg1, arg2](GAsyncReadyCallback cb, gpointer data) { \
                c_fn_base##_async(ptr, arg1.c_str(), arg2.c_str(), cb, data); \
            },                                                                 \
            [ptr = m_ptr.get()](GAsyncResult* res) {                           \
                return c_fn_base##_finish(ptr, res) != FALSE;                  \
            });                                                                \
    }

// ============================================================================
// Package getter macros for Database class
// ============================================================================

/**
 * Synchronous package getter returning single package.
 * Usage: PAMAC_CPP_PKG_GETTER(get_pkg, pamac_database_get_pkg)
 */
#define PAMAC_CPP_PKG_GETTER(name, c_fn)                                       \
    [[nodiscard]] AlpmPackagePtr name(const std::string& arg) const            \
    {                                                                          \
        return pamac::utils::to_package_ptr<AlpmPackagePtr>(                \
            c_fn(m_ptr.get(), arg.c_str()),                                    \
            [](auto* p) { return AlpmPackage::create(p); });                   \
    }

/**
 * Synchronous package list getter (no arguments).
 * Usage: PAMAC_CPP_PKGS_GETTER(get_installed_pkgs, pamac_database_get_installed_pkgs)
 */
#define PAMAC_CPP_PKGS_GETTER(name, c_fn)                                      \
    [[nodiscard]] std::vector<AlpmPackagePtr> name() const                     \
    {                                                                          \
        return pamac::utils::to_packages<AlpmPackagePtr>(                   \
            c_fn(m_ptr.get()),                                                 \
            [](auto* p) { return AlpmPackage::create(static_cast<PamacAlpmPackage*>(p)); }); \
    }

/**
 * Synchronous package list getter (one string argument).
 * Usage: PAMAC_CPP_PKGS_GETTER_ARG(get_repo_pkgs, pamac_database_get_repo_pkgs)
 */
#define PAMAC_CPP_PKGS_GETTER_ARG(name, c_fn)                                  \
    [[nodiscard]] std::vector<AlpmPackagePtr> name(const std::string& arg) const \
    {                                                                          \
        return pamac::utils::to_packages<AlpmPackagePtr>(                   \
            c_fn(m_ptr.get(), arg.c_str()),                                    \
            [](auto* p) { return AlpmPackage::create(static_cast<PamacAlpmPackage*>(p)); }); \
    }

/**
 * Boolean checker using has/is pattern.
 * Usage: PAMAC_CPP_BOOL_CHECKER(has_installed_satisfier, pamac_database_has_installed_satisfier)
 */
#define PAMAC_CPP_BOOL_CHECKER(name, c_fn)                                     \
    [[nodiscard]] bool name(const std::string& arg) const                      \
    {                                                                          \
        return c_fn(m_ptr.get(), arg.c_str()) != FALSE;                        \
    }

