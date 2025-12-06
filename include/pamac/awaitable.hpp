// Copyright 2025 agrinev.
// SPDX-License-Identifier: GPL-3.0-only

/*
 * GLib async operation awaitables for C++20 coroutines.
 * Provides co_await support for GLib async/_finish patterns.
 */

#pragma once

#include <gio/gio.h>

#include <coroutine>
#include <functional>
#include <utility>

namespace pamac {

/**
 * Awaitable for GLib async operations.
 * 
 * Wraps the GLib async/finish pattern for use with C++20 coroutines.
 * The async function is called immediately, and the coroutine suspends
 * until the callback fires.
 * 
 * Template parameters:
 *   ResultType - The type returned by the _finish function
 * 
 * Usage:
 *   auto result = co_await GAsyncAwaitable<PamacUpdates*>(
 *       [&](GAsyncReadyCallback cb, gpointer data) {
 *           pamac_database_get_updates_async(db, cb, data);
 *       },
 *       [&](GAsyncResult* res) {
 *           return pamac_database_get_updates_finish(db, res);
 *       }
 *   );
 */
template<typename ResultType>
class GAsyncAwaitable {
public:
    using AsyncFunc = std::function<void(GAsyncReadyCallback, gpointer)>;
    using FinishFunc = std::function<ResultType(GAsyncResult*)>;

private:
    struct State {
        std::coroutine_handle<> handle;
        GAsyncResult* result = nullptr;
        bool ready = false;
    };

    State m_state;
    FinishFunc m_finish;

public:
    GAsyncAwaitable(AsyncFunc async_func, FinishFunc finish_func)
        : m_finish(std::move(finish_func))
    {
        async_func(
            +[](GObject*, GAsyncResult* res, gpointer user_data) {
                auto* state = static_cast<State*>(user_data);
                state->result = static_cast<GAsyncResult*>(g_object_ref(res));
                state->ready = true;
                if (state->handle) {
                    state->handle.resume();
                }
            },
            &m_state);
    }

    ~GAsyncAwaitable()
    {
        if (m_state.result) {
            g_object_unref(m_state.result);
        }
    }

    // Non-copyable, non-movable
    GAsyncAwaitable(const GAsyncAwaitable&) = delete;
    GAsyncAwaitable& operator=(const GAsyncAwaitable&) = delete;
    GAsyncAwaitable(GAsyncAwaitable&&) = delete;
    GAsyncAwaitable& operator=(GAsyncAwaitable&&) = delete;

    bool await_ready() const noexcept { return m_state.ready; }

    void await_suspend(std::coroutine_handle<> handle) noexcept
    {
        m_state.handle = handle;
        // If result arrived between await_ready and await_suspend, resume now
        if (m_state.ready) {
            handle.resume();
        }
    }

    ResultType await_resume()
    {
        ResultType result = m_finish(m_state.result);
        g_object_unref(m_state.result);
        m_state.result = nullptr;
        return result;
    }
};

/**
 * Specialization for void return type (async operations with no result).
 */
template<>
class GAsyncAwaitable<void> {
public:
    using AsyncFunc = std::function<void(GAsyncReadyCallback, gpointer)>;
    using FinishFunc = std::function<void(GAsyncResult*)>;

private:
    struct State {
        std::coroutine_handle<> handle;
        GAsyncResult* result = nullptr;
        bool ready = false;
    };

    State m_state;
    FinishFunc m_finish;

public:
    GAsyncAwaitable(AsyncFunc async_func, FinishFunc finish_func)
        : m_finish(std::move(finish_func))
    {
        async_func(
            +[](GObject*, GAsyncResult* res, gpointer user_data) {
                auto* state = static_cast<State*>(user_data);
                state->result = static_cast<GAsyncResult*>(g_object_ref(res));
                state->ready = true;
                if (state->handle) {
                    state->handle.resume();
                }
            },
            &m_state);
    }

    ~GAsyncAwaitable()
    {
        if (m_state.result) {
            g_object_unref(m_state.result);
        }
    }

    GAsyncAwaitable(const GAsyncAwaitable&) = delete;
    GAsyncAwaitable& operator=(const GAsyncAwaitable&) = delete;
    GAsyncAwaitable(GAsyncAwaitable&&) = delete;
    GAsyncAwaitable& operator=(GAsyncAwaitable&&) = delete;

    bool await_ready() const noexcept { return m_state.ready; }

    void await_suspend(std::coroutine_handle<> handle) noexcept
    {
        m_state.handle = handle;
        if (m_state.ready) {
            handle.resume();
        }
    }

    void await_resume()
    {
        if (m_finish) {
            m_finish(m_state.result);
        }
        g_object_unref(m_state.result);
        m_state.result = nullptr;
    }
};

} // namespace pamac
