// Copyright 2025 agrinev.
// SPDX-License-Identifier: GPL-3.0-only

/*
 * Signal system for GObject wrappers.
 * 
 * This header provides the complete signal infrastructure:
 * - SignalHost<Derived>: CRTP base class for wrappers
 * - Signal<Args...>: Self-registering signal member
 * - Type traits for GLib → C++ conversion
 * 
 * Usage:
 *   class MyWrapper : public signals::SignalHost<MyWrapper> {
 *       Signal<> signal_ready{this, "ready"};
 *       Signal<const std::string&> signal_message{this, "message"};
 *       Signal<const std::string&, double> signal_progress{this, "progress"};
 *       
 *   public:
 *       MyWrapper(GObject* obj) { 
 *           connect_all_signals(obj);  // One call connects everything!
 *       }
 *   };
 *   
 *   // Client code:
 *   wrapper.signal_message.connect([](const std::string& msg) {
 *       std::cout << msg << std::endl;
 *   });
 */

#pragma once

#include "signals/signal_host.hpp"
#include "signals/signal_adapters.hpp"
#include "signals/signal_traits.hpp"
