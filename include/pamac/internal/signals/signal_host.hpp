// Copyright 2025 agrinev.
// SPDX-License-Identifier: GPL-3.0-only

/*
 * SignalHost - CRTP base class for GObject wrappers with auto-registered signals.
 * 
 * Provides:
 * - Signal<Args...>: Self-registering signal member that connects on bind
 * - connect_all_signals(): Single call to connect all registered signals
 * 
 * Usage:
 *   class MyWrapper : public SignalHost<MyWrapper> {
 *       Signal<> signal_ready{this, "ready"};
 *       Signal<const std::string&> signal_message{this, "message"};
 *       Signal<const std::string&, double> signal_progress{this, "progress"};
 *   public:
 *       MyWrapper(GObject* obj) { connect_all_signals(obj); }
 *   };
 */

#pragma once

#include "signal_adapters.hpp"

#include <glib-object.h>
#include <sigc++/signal.h>

#include <functional>
#include <string>
#include <vector>

namespace pamac::signals {

// ============================================================================
// SignalHost - CRTP base class with signal registration
// ============================================================================

template <typename Derived>
class SignalHost {
    /// Entry in the signal registry - stores a binder lambda
    struct SignalEntry {
        std::function<void(gpointer)> binder;
    };
    
    std::vector<SignalEntry> m_signal_registry;
    gpointer m_gobject{nullptr};

protected:
    /// Register a signal binder (called by Signal constructor)
    void register_signal(std::function<void(gpointer)> binder)
    {
        m_signal_registry.push_back({std::move(binder)});
    }

    /// Connect all registered signals to the GObject
    void connect_all_signals(gpointer gobject)
    {
        m_gobject = gobject;
        for (auto& entry : m_signal_registry) {
            entry.binder(gobject);
        }
    }
    
    /// Get the bound GObject (for later use if needed)
    [[nodiscard]] gpointer gobject() const noexcept { return m_gobject; }

public:
    // ========================================================================
    // Signal - Self-registering signal member
    // ========================================================================
    
    template <typename... Args>
    class Signal {
        sigc::signal<void(Args...)> m_signal;
        gulong m_handler_id{0};
        gpointer m_gobject{nullptr};
        std::string m_signal_name;

    public:
        /// Construct and register with parent SignalHost
        Signal(Derived* host, const char* signal_name)
            : m_signal_name(signal_name)
        {
            host->register_signal([this](gpointer obj) {
                bind(obj);
            });
        }

        ~Signal()
        {
            disconnect();
        }

        // Non-copyable
        Signal(const Signal&) = delete;
        Signal& operator=(const Signal&) = delete;

        // Movable (but invalidates registration - use with care)
        Signal(Signal&& other) noexcept
            : m_signal(std::move(other.m_signal))
            , m_handler_id(other.m_handler_id)
            , m_gobject(other.m_gobject)
            , m_signal_name(std::move(other.m_signal_name))
        {
            other.m_handler_id = 0;
            other.m_gobject = nullptr;
        }

        Signal& operator=(Signal&& other) noexcept
        {
            if (this != &other) {
                disconnect();
                m_signal = std::move(other.m_signal);
                m_handler_id = other.m_handler_id;
                m_gobject = other.m_gobject;
                m_signal_name = std::move(other.m_signal_name);
                other.m_handler_id = 0;
                other.m_gobject = nullptr;
            }
            return *this;
        }

        /// Get the underlying sigc++ signal for .connect()
        [[nodiscard]] auto& signal() { return m_signal; }
        [[nodiscard]] const auto& signal() const { return m_signal; }

        /// Allow implicit conversion to sigc::signal for convenient .connect()
        [[nodiscard]] operator sigc::signal<void(Args...)>&() { return m_signal; }

        /// Convenience: direct connect
        template <typename SlotT>
        sigc::connection connect(SlotT&& slot)
        {
            return m_signal.connect(std::forward<SlotT>(slot));
        }

        /// Check if connected to GObject
        [[nodiscard]] bool is_connected() const noexcept
        {
            return m_handler_id != 0;
        }

        /// Disconnect from GObject signal
        void disconnect()
        {
            if (m_gobject && m_handler_id) {
                g_signal_handler_disconnect(m_gobject, m_handler_id);
                m_handler_id = 0;
                m_gobject = nullptr;
            }
        }

    private:
        /// Bind to a GObject (called by connect_all_signals)
        void bind(gpointer gobject)
        {
            disconnect(); // Disconnect previous if any
            m_gobject = gobject;
            
            if constexpr (sizeof...(Args) == 0) {
                m_handler_id = connect_gobject_signal(
                    gobject, m_signal_name.c_str(), m_signal
                );
            } else if constexpr (sizeof...(Args) == 1) {
                m_handler_id = connect_gobject_signal<Args...>(
                    gobject, m_signal_name.c_str(), m_signal
                );
            } else if constexpr (sizeof...(Args) == 2) {
                m_handler_id = connect_gobject_signal<Args...>(
                    gobject, m_signal_name.c_str(), m_signal
                );
            } else if constexpr (sizeof...(Args) == 3) {
                m_handler_id = connect_gobject_signal<Args...>(
                    gobject, m_signal_name.c_str(), m_signal
                );
            } else if constexpr (sizeof...(Args) == 4) {
                m_handler_id = connect_gobject_signal<Args...>(
                    gobject, m_signal_name.c_str(), m_signal
                );
            } else {
                static_assert(sizeof...(Args) <= 4, 
                    "Signal supports up to 4 arguments. Add more adapters if needed.");
            }
        }
    };
};

} // namespace pamac::signals
