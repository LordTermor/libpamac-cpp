// Copyright 2025 agrinev.
// SPDX-License-Identifier: GPL-3.0-only

/*
 * GObject signal callback adapters for different arities.
 * These are the unavoidable C function signatures needed for g_signal_connect.
 */

#pragma once

#include "signal_traits.hpp"

#include <glib-object.h>
#include <sigc++/signal.h>

namespace pamac::signals {

// ============================================================================
// Adapter base - stores pointer to sigc++ signal
// ============================================================================

template <typename SignalType>
struct AdapterBase {
    SignalType* signal;
};

// ============================================================================
// Arity 0: void()
// ============================================================================

template <typename SignalType>
struct Adapter0 : AdapterBase<SignalType> {
    static void callback(gpointer, gpointer user_data)
    {
        auto* self = static_cast<Adapter0*>(user_data);
        self->signal->emit();
    }
};

// ============================================================================
// Arity 1: void(A1)
// ============================================================================

template <typename SignalType, typename A1>
struct Adapter1 : AdapterBase<SignalType> {
    using C1 = typename GArgTrait<A1>::CType;
    
    static void callback(gpointer, C1 arg1, gpointer user_data)
    {
        auto* self = static_cast<Adapter1*>(user_data);
        self->signal->emit(GArgTrait<A1>::convert(arg1));
    }
};

// ============================================================================
// Arity 2: void(A1, A2)
// ============================================================================

template <typename SignalType, typename A1, typename A2>
struct Adapter2 : AdapterBase<SignalType> {
    using C1 = typename GArgTrait<A1>::CType;
    using C2 = typename GArgTrait<A2>::CType;
    
    static void callback(gpointer, C1 arg1, C2 arg2, gpointer user_data)
    {
        auto* self = static_cast<Adapter2*>(user_data);
        self->signal->emit(
            GArgTrait<A1>::convert(arg1),
            GArgTrait<A2>::convert(arg2)
        );
    }
};

// ============================================================================
// Arity 3: void(A1, A2, A3)
// ============================================================================

template <typename SignalType, typename A1, typename A2, typename A3>
struct Adapter3 : AdapterBase<SignalType> {
    using C1 = typename GArgTrait<A1>::CType;
    using C2 = typename GArgTrait<A2>::CType;
    using C3 = typename GArgTrait<A3>::CType;
    
    static void callback(gpointer, C1 arg1, C2 arg2, C3 arg3, gpointer user_data)
    {
        auto* self = static_cast<Adapter3*>(user_data);
        self->signal->emit(
            GArgTrait<A1>::convert(arg1),
            GArgTrait<A2>::convert(arg2),
            GArgTrait<A3>::convert(arg3)
        );
    }
};

// ============================================================================
// Arity 4: void(A1, A2, A3, A4)
// ============================================================================

template <typename SignalType, typename A1, typename A2, typename A3, typename A4>
struct Adapter4 : AdapterBase<SignalType> {
    using C1 = typename GArgTrait<A1>::CType;
    using C2 = typename GArgTrait<A2>::CType;
    using C3 = typename GArgTrait<A3>::CType;
    using C4 = typename GArgTrait<A4>::CType;
    
    static void callback(gpointer, C1 arg1, C2 arg2, C3 arg3, C4 arg4, gpointer user_data)
    {
        auto* self = static_cast<Adapter4*>(user_data);
        self->signal->emit(
            GArgTrait<A1>::convert(arg1),
            GArgTrait<A2>::convert(arg2),
            GArgTrait<A3>::convert(arg3),
            GArgTrait<A4>::convert(arg4)
        );
    }
};

// ============================================================================
// connect_gobject_signal - Generic connection function
// ============================================================================

namespace detail {

/// RAII guard for adapter cleanup via g_signal_connect_data
template <typename AdapterType>
gulong connect_with_cleanup(
    gpointer gobject,
    const char* signal_name,
    GCallback callback,
    AdapterType* adapter)
{
    return g_signal_connect_data(
        gobject,
        signal_name,
        callback,
        adapter,
        [](gpointer data, GClosure*) { 
            delete static_cast<AdapterType*>(data); 
        },
        GConnectFlags(0)
    );
}

} // namespace detail

/// Connect a GObject signal to a sigc++ signal (arity 0)
template <typename SignalType>
gulong connect_gobject_signal(
    gpointer gobject,
    const char* signal_name,
    SignalType& sigc_signal)
{
    using Adapter = Adapter0<SignalType>;
    auto* adapter = new Adapter{{&sigc_signal}};
    return detail::connect_with_cleanup(
        gobject, signal_name,
        G_CALLBACK(Adapter::callback),
        adapter
    );
}

/// Connect a GObject signal to a sigc++ signal (arity 1)
template <typename A1, typename SignalType>
gulong connect_gobject_signal(
    gpointer gobject,
    const char* signal_name,
    SignalType& sigc_signal)
{
    using Adapter = Adapter1<SignalType, A1>;
    auto* adapter = new Adapter{{&sigc_signal}};
    return detail::connect_with_cleanup(
        gobject, signal_name,
        G_CALLBACK(Adapter::callback),
        adapter
    );
}

/// Connect a GObject signal to a sigc++ signal (arity 2)
template <typename A1, typename A2, typename SignalType>
gulong connect_gobject_signal(
    gpointer gobject,
    const char* signal_name,
    SignalType& sigc_signal)
{
    using Adapter = Adapter2<SignalType, A1, A2>;
    auto* adapter = new Adapter{{&sigc_signal}};
    return detail::connect_with_cleanup(
        gobject, signal_name,
        G_CALLBACK(Adapter::callback),
        adapter
    );
}

/// Connect a GObject signal to a sigc++ signal (arity 3)
template <typename A1, typename A2, typename A3, typename SignalType>
gulong connect_gobject_signal(
    gpointer gobject,
    const char* signal_name,
    SignalType& sigc_signal)
{
    using Adapter = Adapter3<SignalType, A1, A2, A3>;
    auto* adapter = new Adapter{{&sigc_signal}};
    return detail::connect_with_cleanup(
        gobject, signal_name,
        G_CALLBACK(Adapter::callback),
        adapter
    );
}

/// Connect a GObject signal to a sigc++ signal (arity 4)
template <typename A1, typename A2, typename A3, typename A4, typename SignalType>
gulong connect_gobject_signal(
    gpointer gobject,
    const char* signal_name,
    SignalType& sigc_signal)
{
    using Adapter = Adapter4<SignalType, A1, A2, A3, A4>;
    auto* adapter = new Adapter{{&sigc_signal}};
    return detail::connect_with_cleanup(
        gobject, signal_name,
        G_CALLBACK(Adapter::callback),
        adapter
    );
}

} // namespace pamac::signals
