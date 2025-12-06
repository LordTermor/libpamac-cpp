// Copyright 2025 agrinev.
// SPDX-License-Identifier: GPL-3.0-only

/*
 * Type traits for GObject signal argument conversion.
 * Maps C++ types to their GLib C equivalents and provides conversion functions.
 */

#pragma once

#include <glib.h>

#include <string>
#include <type_traits>
#include <vector>

namespace pamac::signals {

// ============================================================================
// GArgTrait - Maps C++ types to GLib callback argument types
// ============================================================================

template <typename T>
struct GArgTrait;

// void (no argument)
template <>
struct GArgTrait<void> {
    // No CType needed
};

// std::string <- const gchar*
template <>
struct GArgTrait<std::string> {
    using CType = const gchar*;
    
    static std::string convert(CType v) { 
        return v ? std::string(v) : std::string{}; 
    }
};

// const std::string& - same as std::string
template <>
struct GArgTrait<const std::string&> {
    using CType = const gchar*;
    
    static std::string convert(CType v) { 
        return v ? std::string(v) : std::string{}; 
    }
};

// bool <- gboolean
template <>
struct GArgTrait<bool> {
    using CType = gboolean;
    
    static bool convert(CType v) { 
        return v != FALSE; 
    }
};

// double <- gdouble
template <>
struct GArgTrait<double> {
    using CType = gdouble;
    
    static double convert(CType v) { 
        return v; 
    }
};

// int <- gint
template <>
struct GArgTrait<int> {
    using CType = gint;
    
    static int convert(CType v) { 
        return v; 
    }
};

// uint <- guint
template <>
struct GArgTrait<unsigned int> {
    using CType = guint;
    
    static unsigned int convert(CType v) { 
        return v; 
    }
};

// std::vector<std::string> <- GPtrArray*
template <>
struct GArgTrait<std::vector<std::string>> {
    using CType = GPtrArray*;
    
    static std::vector<std::string> convert(CType arr) {
        std::vector<std::string> result;
        if (arr) {
            result.reserve(arr->len);
            for (guint i = 0; i < arr->len; ++i) {
                auto* str = static_cast<const gchar*>(g_ptr_array_index(arr, i));
                if (str) {
                    result.emplace_back(str);
                }
            }
        }
        return result;
    }
};

// const std::vector<std::string>& - same as std::vector<std::string>
template <>
struct GArgTrait<const std::vector<std::string>&> {
    using CType = GPtrArray*;
    
    static std::vector<std::string> convert(CType arr) {
        return GArgTrait<std::vector<std::string>>::convert(arr);
    }
};

// ============================================================================
// Helper to get the C type for a C++ type
// ============================================================================

template <typename T>
using GCType = typename GArgTrait<std::remove_cvref_t<T>>::CType;

// ============================================================================
// Helper to strip reference/const for trait lookup
// ============================================================================

template <typename T>
struct decay_arg {
    using type = std::remove_cvref_t<T>;
};

template <typename T>
using decay_arg_t = typename decay_arg<T>::type;

} // namespace pamac::signals
