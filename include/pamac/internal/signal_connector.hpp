// Copyright 2025 agrinev.
// SPDX-License-Identifier: GPL-3.0-only

/*
 * RAII signal connection utilities for GObject signals with libsigc++.
 * Provides automatic connection/disconnection and type-safe signal binding.
 */

#pragma once

#include <glib-object.h>
#include <sigc++/signal.h>

#include <functional>
#include <memory>
#include <tuple>
#include <utility>
#include <vector>

namespace pamac::utils {

// ============================================================================
// Signal connection RAII wrapper
// ============================================================================

/**
 * RAII wrapper for a single GObject signal connection.
 * Automatically disconnects on destruction.
 */
class SignalConnection {
    gpointer m_object{nullptr};
    gulong m_handler_id{0};

public:
    SignalConnection() = default;

    SignalConnection(gpointer object, gulong handler_id)
        : m_object(object)
        , m_handler_id(handler_id)
    {
    }

    ~SignalConnection()
    {
        disconnect();
    }

    // Non-copyable
    SignalConnection(const SignalConnection&) = delete;
    SignalConnection& operator=(const SignalConnection&) = delete;

    // Movable
    SignalConnection(SignalConnection&& other) noexcept
        : m_object(other.m_object)
        , m_handler_id(other.m_handler_id)
    {
        other.m_object = nullptr;
        other.m_handler_id = 0;
    }

    SignalConnection& operator=(SignalConnection&& other) noexcept
    {
        if (this != &other) {
            disconnect();
            m_object = other.m_object;
            m_handler_id = other.m_handler_id;
            other.m_object = nullptr;
            other.m_handler_id = 0;
        }
        return *this;
    }

    void disconnect()
    {
        if (m_object && m_handler_id) {
            g_signal_handler_disconnect(m_object, m_handler_id);
            m_object = nullptr;
            m_handler_id = 0;
        }
    }

    [[nodiscard]] bool is_connected() const noexcept
    {
        return m_handler_id != 0;
    }

    [[nodiscard]] gulong handler_id() const noexcept
    {
        return m_handler_id;
    }
};

// ============================================================================
// Signal connector - manages multiple signal connections
// ============================================================================

/**
 * Manages multiple GObject signal connections.
 * Automatically disconnects all on destruction.
 */
class SignalConnector {
    std::vector<SignalConnection> m_connections;

public:
    SignalConnector() = default;
    ~SignalConnector() = default;

    // Non-copyable
    SignalConnector(const SignalConnector&) = delete;
    SignalConnector& operator=(const SignalConnector&) = delete;

    // Movable
    SignalConnector(SignalConnector&&) noexcept = default;
    SignalConnector& operator=(SignalConnector&&) noexcept = default;

    /**
     * Add a signal connection.
     */
    void add(SignalConnection&& conn)
    {
        m_connections.push_back(std::move(conn));
    }

    /**
     * Disconnect all signals.
     */
    void disconnect_all()
    {
        m_connections.clear();
    }

    /**
     * Get number of active connections.
     */
    [[nodiscard]] std::size_t size() const noexcept
    {
        return m_connections.size();
    }
};

// ============================================================================
// GObject signal callback adapters for libsigc++
// ============================================================================

/**
 * Adapter for GObject signal with no arguments.
 */
template <typename SignalType>
struct SignalAdapter0 {
    SignalType* signal;

    static void callback(gpointer, gpointer user_data)
    {
        auto* adapter = static_cast<SignalAdapter0*>(user_data);
        adapter->signal->emit();
    }
};

/**
 * Adapter for GObject signal with 1 string argument.
 */
template <typename SignalType>
struct SignalAdapter1String {
    SignalType* signal;

    static void callback(gpointer, const gchar* arg1, gpointer user_data)
    {
        auto* adapter = static_cast<SignalAdapter1String*>(user_data);
        adapter->signal->emit(std::string(arg1 ? arg1 : ""));
    }
};

/**
 * Adapter for GObject signal with 1 boolean argument.
 */
template <typename SignalType>
struct SignalAdapter1Bool {
    SignalType* signal;

    static void callback(gpointer, gboolean arg1, gpointer user_data)
    {
        auto* adapter = static_cast<SignalAdapter1Bool*>(user_data);
        adapter->signal->emit(arg1 != FALSE);
    }
};

/**
 * Adapter for GObject signal with 2 string arguments and 1 double.
 */
template <typename SignalType>
struct SignalAdapter2StringDouble {
    SignalType* signal;

    static void callback(gpointer, const gchar* arg1, const gchar* arg2, 
                        gdouble arg3, gpointer user_data)
    {
        auto* adapter = static_cast<SignalAdapter2StringDouble*>(user_data);
        adapter->signal->emit(
            std::string(arg1 ? arg1 : ""),
            std::string(arg2 ? arg2 : ""),
            arg3
        );
    }
};

/**
 * Adapter for GObject signal with 3 string arguments and 1 double.
 */
template <typename SignalType>
struct SignalAdapter3StringDouble {
    SignalType* signal;

    static void callback(gpointer, const gchar* arg1, const gchar* arg2,
                        const gchar* arg3, gdouble arg4, gpointer user_data)
    {
        auto* adapter = static_cast<SignalAdapter3StringDouble*>(user_data);
        adapter->signal->emit(
            std::string(arg1 ? arg1 : ""),
            std::string(arg2 ? arg2 : ""),
            std::string(arg3 ? arg3 : ""),
            arg4
        );
    }
};

/**
 * Adapter for GObject signal with 1 string and 1 GPtrArray of strings.
 */
template <typename SignalType>
struct SignalAdapter1StringArray {
    SignalType* signal;

    static void callback(gpointer, const gchar* arg1, GPtrArray* arg2, gpointer user_data)
    {
        auto* adapter = static_cast<SignalAdapter1StringArray*>(user_data);
        std::vector<std::string> vec;
        if (arg2) {
            for (guint i = 0; i < arg2->len; ++i) {
                auto* str = static_cast<const gchar*>(g_ptr_array_index(arg2, i));
                if (str) {
                    vec.emplace_back(str);
                }
            }
        }
        adapter->signal->emit(std::string(arg1 ? arg1 : ""), vec);
    }
};

// ============================================================================
// Helper: Connect GObject signal to libsigc++ signal (no args)
// ============================================================================

template <typename SigcSignal>
[[nodiscard]] inline SignalConnection connect_signal_0(
    gpointer gobject,
    const char* signal_name,
    SigcSignal& sigc_signal)
{
    auto* adapter = new SignalAdapter0<SigcSignal>{&sigc_signal};
    
    gulong handler_id = g_signal_connect_data(
        gobject,
        signal_name,
        G_CALLBACK(SignalAdapter0<SigcSignal>::callback),
        adapter,
        [](gpointer data, GClosure*) { delete static_cast<SignalAdapter0<SigcSignal>*>(data); },
        GConnectFlags(0)
    );
    
    return SignalConnection(gobject, handler_id);
}

// ============================================================================
// Helper: Connect GObject signal to libsigc++ signal (1 string arg)
// ============================================================================

template <typename SigcSignal>
[[nodiscard]] inline SignalConnection connect_signal_1_string(
    gpointer gobject,
    const char* signal_name,
    SigcSignal& sigc_signal)
{
    auto* adapter = new SignalAdapter1String<SigcSignal>{&sigc_signal};
    
    gulong handler_id = g_signal_connect_data(
        gobject,
        signal_name,
        G_CALLBACK(SignalAdapter1String<SigcSignal>::callback),
        adapter,
        [](gpointer data, GClosure*) { delete static_cast<SignalAdapter1String<SigcSignal>*>(data); },
        GConnectFlags(0)
    );
    
    return SignalConnection(gobject, handler_id);
}

// ============================================================================
// Helper: Connect GObject signal to libsigc++ signal (1 bool arg)
// ============================================================================

template <typename SigcSignal>
[[nodiscard]] inline SignalConnection connect_signal_1_bool(
    gpointer gobject,
    const char* signal_name,
    SigcSignal& sigc_signal)
{
    auto* adapter = new SignalAdapter1Bool<SigcSignal>{&sigc_signal};
    
    gulong handler_id = g_signal_connect_data(
        gobject,
        signal_name,
        G_CALLBACK(SignalAdapter1Bool<SigcSignal>::callback),
        adapter,
        [](gpointer data, GClosure*) { delete static_cast<SignalAdapter1Bool<SigcSignal>*>(data); },
        GConnectFlags(0)
    );
    
    return SignalConnection(gobject, handler_id);
}

// ============================================================================
// Helper: Connect GObject signal to libsigc++ signal (2 strings + double)
// ============================================================================

template <typename SigcSignal>
[[nodiscard]] inline SignalConnection connect_signal_2_string_double(
    gpointer gobject,
    const char* signal_name,
    SigcSignal& sigc_signal)
{
    auto* adapter = new SignalAdapter2StringDouble<SigcSignal>{&sigc_signal};
    
    gulong handler_id = g_signal_connect_data(
        gobject,
        signal_name,
        G_CALLBACK(SignalAdapter2StringDouble<SigcSignal>::callback),
        adapter,
        [](gpointer data, GClosure*) { 
            delete static_cast<SignalAdapter2StringDouble<SigcSignal>*>(data); 
        },
        GConnectFlags(0)
    );
    
    return SignalConnection(gobject, handler_id);
}

// ============================================================================
// Helper: Connect GObject signal to libsigc++ signal (3 strings + double)
// ============================================================================

template <typename SigcSignal>
[[nodiscard]] inline SignalConnection connect_signal_3_string_double(
    gpointer gobject,
    const char* signal_name,
    SigcSignal& sigc_signal)
{
    auto* adapter = new SignalAdapter3StringDouble<SigcSignal>{&sigc_signal};
    
    gulong handler_id = g_signal_connect_data(
        gobject,
        signal_name,
        G_CALLBACK(SignalAdapter3StringDouble<SigcSignal>::callback),
        adapter,
        [](gpointer data, GClosure*) { 
            delete static_cast<SignalAdapter3StringDouble<SigcSignal>*>(data); 
        },
        GConnectFlags(0)
    );
    
    return SignalConnection(gobject, handler_id);
}

// ============================================================================
// Helper: Connect GObject signal to libsigc++ signal (string + array)
// ============================================================================

template <typename SigcSignal>
[[nodiscard]] inline SignalConnection connect_signal_1_string_array(
    gpointer gobject,
    const char* signal_name,
    SigcSignal& sigc_signal)
{
    auto* adapter = new SignalAdapter1StringArray<SigcSignal>{&sigc_signal};
    
    gulong handler_id = g_signal_connect_data(
        gobject,
        signal_name,
        G_CALLBACK(SignalAdapter1StringArray<SigcSignal>::callback),
        adapter,
        [](gpointer data, GClosure*) { 
            delete static_cast<SignalAdapter1StringArray<SigcSignal>*>(data); 
        },
        GConnectFlags(0)
    );
    
    return SignalConnection(gobject, handler_id);
}

} // namespace pamac::utils
