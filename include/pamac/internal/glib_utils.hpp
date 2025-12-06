// Copyright 2025 agrinev.
// SPDX-License-Identifier: GPL-3.0-only

/*
 * GLib conversion utilities for pamac library.
 * Provides functions to convert between GLib types and C++ standard types.
 */

#pragma once

#include "pamac/types.hpp"

#include <glib.h>
#include <glib-object.h>

#include <chrono>
#include <concepts>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace pamac::utils {

// ============================================================================
// Concepts for GLib types
// ============================================================================

/// GLib array-like containers (GPtrArray)
template <typename T>
concept GLibArray = std::is_same_v<std::remove_cv_t<T>, GPtrArray>;

/// GLib hash table types (GHashTable, GGenericSet is typedef for GHashTable)
template <typename T>
concept GLibHashTable = std::is_same_v<std::remove_cv_t<T>, GHashTable>;

/// Null-terminated string array
template <typename T>
concept GLibStringArray = std::is_same_v<std::remove_cv_t<T>, gchar*>;

// ============================================================================
// Concepts for STL containers
// ============================================================================

namespace detail {

template <typename T>
struct is_vector : std::false_type {};

template <typename T, typename A>
struct is_vector<std::vector<T, A>> : std::true_type {};

template <typename T>
struct is_unordered_set : std::false_type {};

template <typename K, typename H, typename E, typename A>
struct is_unordered_set<std::unordered_set<K, H, E, A>> : std::true_type {};

template <typename T>
struct is_unordered_map : std::false_type {};

template <typename K, typename V, typename H, typename E, typename A>
struct is_unordered_map<std::unordered_map<K, V, H, E, A>> : std::true_type {};

} // namespace detail

template <typename T>
concept StlVector = detail::is_vector<T>::value;

template <typename T>
concept StlUnorderedSet = detail::is_unordered_set<T>::value;

template <typename T>
concept StlUnorderedMap = detail::is_unordered_map<T>::value;

template <typename T>
concept StlSequenceContainer = StlVector<T>;

template <typename T>
concept StlAssociativeContainer = StlUnorderedSet<T> || StlUnorderedMap<T>;

// ============================================================================
// String conversions
// ============================================================================

/**
 * Convert a GLib string to std::string, taking ownership of the gchar*.
 * The input string is freed after conversion.
 * @param str GLib string (will be freed)
 * @return Converted std::string
 */
inline auto to_string(gchar* str) -> std::string
{
    if (!str) {
        return {};
    }
    std::string result(str);
    g_free(str);
    return result;
}

/**
 * Convert a GLib string to std::string_view without taking ownership.
 * The input string is NOT freed - caller must ensure lifetime.
 * @param str GLib string (not freed)
 * @return string_view into the gchar* data
 */
inline auto to_string_view(const gchar* str) -> std::string_view
{
    if (!str) {
        return {};
    }
    return std::string_view(str);
}

// ============================================================================
// Array conversions - generic template with constexpr dispatch
// ============================================================================

/**
 * Convert GLib array types to std::vector.
 * Supports: gchar**, GGenericArray*, GPtrArray*
 * Does NOT take ownership of the array or its contents.
 * 
 * @tparam T Element type for the result vector
 * @tparam ArrayT GLib array type (auto-deduced)
 * @param arr GLib array pointer
 * @return Vector of converted elements
 */
template <typename T = std::string, typename ArrayT>
auto to_vec(ArrayT* arr) -> std::vector<T>
{
    std::vector<T> result;
    
    if (!arr) {
        return result;
    }
    
    if constexpr (std::is_same_v<ArrayT, gchar*>) {
        // Null-terminated string array (gchar**)
        // Note: arr is gchar** passed as gchar** - handled by pointer decay
        static_assert(std::is_same_v<T, std::string>, 
                      "gchar** conversion only supports std::string");
    } else if constexpr (std::is_same_v<ArrayT, GPtrArray>) {
        // GPtrArray of strings
        result.reserve(arr->len);
        for (guint i = 0; i < arr->len; ++i) {
            if constexpr (std::is_same_v<T, std::string>) {
                auto* str = static_cast<const gchar*>(g_ptr_array_index(arr, i));
                if (str) {
                    result.emplace_back(str);
                }
            } else {
                // For other types, assume direct cast
                auto* elem = static_cast<T*>(g_ptr_array_index(arr, i));
                if (elem) {
                    result.push_back(*elem);
                }
            }
        }
    }
    
    return result;
}

/**
 * Overload for null-terminated gchar** arrays.
 */
template <typename T = std::string>
auto to_vec(gchar** arr) -> std::vector<T>
{
    static_assert(std::is_same_v<T, std::string>, 
                  "gchar** conversion only supports std::string");
    
    std::vector<T> result;
    if (!arr) {
        return result;
    }
    
    for (gchar** p = arr; *p != nullptr; ++p) {
        result.emplace_back(*p);
    }
    return result;
}

// ============================================================================
// DateTime conversions
// ============================================================================

/**
 * Convert a GDateTime to std::chrono::system_clock::time_point.
 * Does NOT take ownership of the GDateTime.
 * @param dt GDateTime pointer (not freed)
 * @return Converted time_point
 */
inline auto to_chrono(GDateTime* dt) -> time_point
{
    if (!dt) {
        return time_point{};
    }
    gint64 unix_time = g_date_time_to_unix(dt);
    return time_point{std::chrono::seconds{unix_time}};
}

/**
 * Convert a GDateTime to optional time_point.
 * Handles null input gracefully.
 * @param dt GDateTime pointer (may be null, not freed)
 * @return std::optional containing time_point if dt is valid, nullopt otherwise
 */
inline auto to_optional_chrono(GDateTime* dt) -> std::optional<time_point>
{
    if (!dt) {
        return std::nullopt;
    }
    return to_chrono(dt);
}

// ============================================================================
// Unified STL container conversion - specializations by container type
// ============================================================================

/**
 * Convert GLib array to std::vector.
 * 
 * Usage:
 *   to_stl<std::vector<std::string>>(gptr_array)
 *   to_stl<std::vector<std::string>>(gchar_array)
 *   to_stl<std::vector<AlpmPackagePtr>>(arr, [](auto* p) { return AlpmPackage::create(p); })
 */
template <StlVector Container, typename GLibT, typename FactoryFn = std::nullptr_t>
auto to_stl(GLibT* arr, FactoryFn&& factory = nullptr) -> Container
{
    using ValueT = typename Container::value_type;
    Container result;
    
    if (!arr) {
        return result;
    }
    
    if constexpr (GLibArray<GLibT>) {
        // GPtrArray / GGenericArray
        result.reserve(arr->len);
        for (guint i = 0; i < arr->len; ++i) {
            auto* elem = g_ptr_array_index(arr, i);
            if (!elem) continue;
            
            if constexpr (!std::is_same_v<FactoryFn, std::nullptr_t>) {
                // Use factory function
                if (auto converted = factory(elem)) {
                    result.push_back(std::move(converted));
                }
            } else if constexpr (std::is_same_v<ValueT, std::string>) {
                result.emplace_back(static_cast<const gchar*>(elem));
            } else {
                result.push_back(*static_cast<ValueT*>(elem));
            }
        }
    } else if constexpr (GLibStringArray<std::remove_pointer_t<GLibT>>) {
        // gchar** null-terminated array
        static_assert(std::is_same_v<ValueT, std::string>,
                      "gchar** conversion only supports std::string");
        for (auto** p = arr; *p != nullptr; ++p) {
            result.emplace_back(*p);
        }
    }
    
    return result;
}

/**
 * Convert GLib hash table to std::unordered_set.
 * 
 * Usage:
 *   to_stl<std::unordered_set<std::string>>(ghash_set)
 */
template <StlUnorderedSet Container, typename GLibT>
    requires GLibHashTable<GLibT>
auto to_stl(GLibT* table) -> Container
{
    using KeyT = typename Container::key_type;
    Container result;
    
    if (!table) {
        return result;
    }
    
    GHashTableIter iter;
    gpointer key;
    g_hash_table_iter_init(&iter, table);
    while (g_hash_table_iter_next(&iter, &key, nullptr)) {
        if (key) {
            if constexpr (std::is_same_v<KeyT, std::string>) {
                result.emplace(static_cast<const char*>(key));
            } else {
                result.emplace(*static_cast<KeyT*>(key));
            }
        }
    }
    
    return result;
}

/**
 * Convert GLib hash table to std::unordered_map.
 * 
 * Usage:
 *   to_stl<std::unordered_map<std::string, std::string>>(ghash_table)
 */
template <StlUnorderedMap Container, typename GLibT>
    requires GLibHashTable<GLibT>
auto to_stl(GLibT* table) -> Container
{
    using KeyT = typename Container::key_type;
    using MappedT = typename Container::mapped_type;
    Container result;
    
    if (!table) {
        return result;
    }
    
    GHashTableIter iter;
    gpointer key, value;
    g_hash_table_iter_init(&iter, table);
    while (g_hash_table_iter_next(&iter, &key, &value)) {
        if (key && value) {
            if constexpr (std::is_same_v<KeyT, std::string> && 
                          std::is_same_v<MappedT, std::string>) {
                result.emplace(
                    static_cast<const char*>(key),
                    static_cast<const char*>(value)
                );
            } else {
                result.emplace(
                    *static_cast<KeyT*>(key),
                    *static_cast<MappedT*>(value)
                );
            }
        }
    }
    
    return result;
}

/**
 * Create a shared_ptr with g_object_unref as custom deleter.
 * Takes ownership of the GObject by adding a reference.
 * @param obj GObject pointer
 * @return shared_ptr with custom deleter
 */
template <typename T>
auto make_gobject_ptr(T* obj) -> std::shared_ptr<T>
{
    if (!obj) {
        return nullptr;
    }
    // Add a reference since we're taking ownership
    g_object_ref(obj);
    return std::shared_ptr<T>(obj, [](T* p) {
        if (p) {
            g_object_unref(p);
        }
    });
}

/**
 * Create a shared_ptr with g_object_unref as custom deleter.
 * Does NOT add a reference - assumes caller is transferring ownership.
 * @param obj GObject pointer (ownership transferred)
 * @return shared_ptr with custom deleter
 */
template <typename T>
auto wrap_gobject_ptr(T* obj) -> std::shared_ptr<T>
{
    if (!obj) {
        return nullptr;
    }
    return std::shared_ptr<T>(obj, [](T* p) {
        if (p) {
            g_object_unref(p);
        }
    });
}

// ============================================================================
// Package conversion helpers
// ============================================================================

/**
 * Convert a single PamacPackage-derived pointer to a shared_ptr.
 * Uses a factory function to create the appropriate wrapper type.
 * 
 * @tparam PtrT Target shared_ptr type (e.g., AlpmPackagePtr)
 * @tparam FactoryFn Factory function type
 * @param ptr Raw GObject pointer
 * @param factory Factory function to create the wrapper
 * @return Shared pointer to the package wrapper
 */
template <typename PtrT, typename FactoryFn>
auto to_package_ptr(auto* ptr, FactoryFn&& factory) -> PtrT
{
    return ptr ? factory(ptr) : nullptr;
}

/**
 * Convert GPtrArray of PamacPackage-derived pointers to vector of shared_ptrs.
 * Uses a factory function to create the appropriate wrapper type.
 * 
 * @tparam PtrT Target shared_ptr type (e.g., AlpmPackagePtr)
 * @tparam FactoryFn Factory function type
 * @param arr GPtrArray of raw GObject pointers
 * @param factory Factory function to create wrappers
 * @return Vector of shared pointers to package wrappers
 */
template <typename PtrT, typename FactoryFn>
auto to_packages(GPtrArray* arr, FactoryFn&& factory) -> std::vector<PtrT>
{
    return to_stl<std::vector<PtrT>>(
        arr, 
        [&factory](auto* p) { return factory(p); }
    );
}

} // namespace pamac::utils
