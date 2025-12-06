// Copyright 2025 agrinev.
// SPDX-License-Identifier: GPL-3.0-only

/*
 * Signal connection macros for libsigc++ with GObject.
 * Provides RAII-based signal connection helpers.
 */

#pragma once

#include "signal_connector.hpp"

#include <glib-object.h>
#include <sigc++/signal.h>

#include <tuple>
#include <utility>

namespace pamac::utils {

// ============================================================================
// AutoSignal - RAII wrapper that manages a single signal + connection
// ============================================================================

template <typename... Args>
class AutoSignal {
    sigc::signal<void(Args...)> m_signal;
    SignalConnection m_connection;

public:
    AutoSignal() = default;
    ~AutoSignal() = default;

    // Non-copyable, movable
    AutoSignal(const AutoSignal&) = delete;
    AutoSignal& operator=(const AutoSignal&) = delete;
    AutoSignal(AutoSignal&&) noexcept = default;
    AutoSignal& operator=(AutoSignal&&) noexcept = default;

    [[nodiscard]] auto& signal() { return m_signal; }
    [[nodiscard]] const auto& signal() const { return m_signal; }

    // Allow implicit conversion to signal for .connect()
    [[nodiscard]] operator sigc::signal<void(Args...)>&() { return m_signal; }

    void set_connection(SignalConnection&& conn)
    {
        m_connection = std::move(conn);
    }
};

// ============================================================================
// SignalManager - Manages all signals for a GObject wrapper
// ============================================================================

template <typename GObjectPtr>
class SignalManager {
    GObjectPtr m_gobject;

public:
    explicit SignalManager(GObjectPtr gobject) : m_gobject(gobject) {}

    // Connect a void() signal
    template <typename SignalT>
    void connect_0(const char* signal_name, SignalT& auto_signal)
    {
        auto_signal.set_connection(
            connect_signal_0(m_gobject, signal_name, auto_signal.signal())
        );
    }

    // Connect a void(string) signal
    template <typename SignalT>
    void connect_1_string(const char* signal_name, SignalT& auto_signal)
    {
        auto_signal.set_connection(
            connect_signal_1_string(m_gobject, signal_name, auto_signal.signal())
        );
    }

    // Connect a void(bool) signal
    template <typename SignalT>
    void connect_1_bool(const char* signal_name, SignalT& auto_signal)
    {
        auto_signal.set_connection(
            connect_signal_1_bool(m_gobject, signal_name, auto_signal.signal())
        );
    }

    // Connect a void(string, string, double) signal
    template <typename SignalT>
    void connect_2_string_double(const char* signal_name, SignalT& auto_signal)
    {
        auto_signal.set_connection(
            connect_signal_2_string_double(m_gobject, signal_name, auto_signal.signal())
        );
    }

    // Connect a void(string, string, string, double) signal
    template <typename SignalT>
    void connect_3_string_double(const char* signal_name, SignalT& auto_signal)
    {
        auto_signal.set_connection(
            connect_signal_3_string_double(m_gobject, signal_name, auto_signal.signal())
        );
    }

    // Connect a void(string, vector<string>) signal
    template <typename SignalT>
    void connect_1_string_array(const char* signal_name, SignalT& auto_signal)
    {
        auto_signal.set_connection(
            connect_signal_1_string_array(m_gobject, signal_name, auto_signal.signal())
        );
    }
};

} // namespace pamac::utils

// ============================================================================
// Simplified signal declaration macros
// ============================================================================

/**
 * Declare an AutoSignal member.
 * Usage: PAMAC_CPP_AUTO_SIGNAL(const std::string&, signal_emit_action)
 * For multiple params: PAMAC_CPP_AUTO_SIGNAL((const std::string&, const std::string&, double), signal_name)
 */
#define PAMAC_CPP_AUTO_SIGNAL(signature, name)                                 \
    pamac::utils::AutoSignal<signature> name

/**
 * Connect signal in signal manager initialization.
 * Usage in init list: PAMAC_CPP_CONNECT_0(signal_start_waiting, "start-waiting")
 */
#define PAMAC_CPP_INIT_SIGNAL_0(name, gsignal_name)                            \
    m_signals.connect_0(gsignal_name, name)

#define PAMAC_CPP_INIT_SIGNAL_1_STRING(name, gsignal_name)                     \
    m_signals.connect_1_string(gsignal_name, name)

#define PAMAC_CPP_INIT_SIGNAL_1_BOOL(name, gsignal_name)                       \
    m_signals.connect_1_bool(gsignal_name, name)

#define PAMAC_CPP_INIT_SIGNAL_2_STRING_DOUBLE(name, gsignal_name)              \
    m_signals.connect_2_string_double(gsignal_name, name)

#define PAMAC_CPP_INIT_SIGNAL_3_STRING_DOUBLE(name, gsignal_name)              \
    m_signals.connect_3_string_double(gsignal_name, name)

#define PAMAC_CPP_INIT_SIGNAL_1_STRING_ARRAY(name, gsignal_name)               \
    m_signals.connect_1_string_array(gsignal_name, name)
