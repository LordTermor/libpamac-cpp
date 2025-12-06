/*
 * Basic usage example for pamac library.
 * Demonstrates Config, Database (sync/async), Transaction signals, and AlpmPackage access.
 * 
 * Build with: g++ -std=c++23 -fcoroutines basic_usage.cpp -o basic_usage \
 *             $(pkg-config --cflags --libs pamac glib-2.0 gobject-2.0 gio-2.0)
 */

#include <pamac/config.hpp>
#include <pamac/database.hpp>
#include <pamac/transaction.hpp>

#include <coroutine>
#include <format>
#include <iostream>
#include <print>
#include <ranges>

using namespace pamac;

// ============================================================================
// Simple task type for demonstration (production code should use libcoro)
// ============================================================================

template<typename T>
struct Task {
    struct promise_type {
        T value;
        std::exception_ptr exception;

        Task get_return_object() { return Task{std::coroutine_handle<promise_type>::from_promise(*this)}; }
        std::suspend_never initial_suspend() noexcept { return {}; }
        std::suspend_always final_suspend() noexcept { return {}; }
        void return_value(T v) { value = std::move(v); }
        void unhandled_exception() { exception = std::current_exception(); }
    };

    std::coroutine_handle<promise_type> handle;

    T get()
    {
        // Pump GLib main context until coroutine completes
        auto* context = g_main_context_default();
        while (!handle.done()) {
            g_main_context_iteration(context, TRUE);
        }
        if (handle.promise().exception) {
            std::rethrow_exception(handle.promise().exception);
        }
        return std::move(handle.promise().value);
    }

    ~Task()
    {
        if (handle) handle.destroy();
    }
};

template<>
struct Task<void> {
    struct promise_type {
        std::exception_ptr exception;

        Task get_return_object() { return Task{std::coroutine_handle<promise_type>::from_promise(*this)}; }
        std::suspend_never initial_suspend() noexcept { return {}; }
        std::suspend_always final_suspend() noexcept { return {}; }
        void return_void() {}
        void unhandled_exception() { exception = std::current_exception(); }
    };

    std::coroutine_handle<promise_type> handle;

    void wait()
    {
        auto* context = g_main_context_default();
        while (!handle.done()) {
            g_main_context_iteration(context, TRUE);
        }
        if (handle.promise().exception) {
            std::rethrow_exception(handle.promise().exception);
        }
    }

    ~Task()
    {
        if (handle) handle.destroy();
    }
};

// ============================================================================
// Example: Synchronous API usage
// ============================================================================

void example_sync_usage()
{
    std::println("=== Synchronous API Usage ===\n");

    auto result = Database::instance();
    if (!result) {
        std::println("Error: Database not initialized");
        return;
    }

    auto& db = result.value().get();

    // Search for packages
    std::println("Searching for 'firefox'...");
    auto packages = db.search_pkgs("firefox");
    std::println("Found {} packages\n", packages.size());

    for (const auto& pkg : packages | std::views::take(3)) {
        std::println("  {} {} - {}", pkg->name(), pkg->version(),
                     pkg->desc().value_or("No description"));
    }

    // Get specific installed package
    std::println("\nGetting 'pacman' package info...");
    if (auto pkg = db.get_installed_pkg("pacman")) {
        std::println("  Name: {}", pkg->name());
        std::println("  Version: {}", pkg->version());
        std::println("  Installed size: {} bytes", pkg->installed_size());

        if (auto date = pkg->install_date()) {
            auto time = std::chrono::system_clock::to_time_t(*date);
            std::println("  Install date: {}", std::ctime(&time));
        }

        // Access ALPM-specific properties
        std::println("  Dependencies:");
        for (const auto& dep : pkg->depends() | std::views::take(5)) {
            std::println("    - {}", dep);
        }

        std::println("  Groups: ");
        for (const auto& grp : pkg->groups()) {
            std::println("    - {}", grp);
        }
    }

    // Repository info
    std::println("\nAvailable repositories:");
    for (const auto& repo : db.get_repos_names()) {
        std::println("  - {}", repo);
    }

    // Check for updates (sync)
    std::println("\nChecking for updates (sync)...");
    auto updates = db.get_updates();
    std::println("  Repo updates: {}", updates.repos_updates().size());
    std::println("  Has updates: {}", updates.has_updates());
}

// ============================================================================
// Example: Asynchronous API usage
// ============================================================================

Task<void> example_async_usage()
{
    std::println("\n=== Asynchronous API Usage ===\n");

    auto result = Database::instance();
    if (!result) {
        std::println("Error: Database not initialized");
        co_return;
    }

    auto& db = result.value().get();

    // Async search
    std::println("Searching for 'qt6' (async)...");
    auto packages = co_await db.search_pkgs_async("qt6");
    std::println("Found {} packages\n", packages.size());

    for(const auto& pkg : packages | std::views::take(3)){
         std::println("  {} {} - {}", pkg->name(), pkg->version(),
                     pkg->desc().value_or("No description"));
    }



  
    // Async get installed packages
    std::println("\nGetting installed packages (async)...");
    auto installed = co_await db.get_installed_pkgs_async();
    std::println("Total installed: {} packages", installed.size());

    // Async get orphans
    std::println("\nGetting orphan packages (async)...");
    auto orphans = co_await db.get_orphans_async();
    std::println("Orphan packages: {}", orphans.size());

    // Async get updates
    std::println("\nChecking for updates (async)...");
    auto updates = co_await db.get_updates_async();
    std::println("Available updates: {}", updates.total_updates());

    if (updates.has_updates()) {
        std::println("\nPackages with updates:");
        for (const auto& pkg : updates.repos_updates() | std::views::take(5)) {
            auto installed_ver = pkg->installed_version().value_or("?");
            std::println("  {} {} -> {}", pkg->name(), installed_ver, pkg->version());
        }
    }

    // Async get files for a package
    if (auto pkg = db.get_installed_pkg("bash")) {
        std::println("\nGetting files for 'bash' (async)...");
        auto files = co_await pkg->get_files_async();
        std::println("Package has {} files", files.size());

        std::println("First 5 files:");
        for (const auto& file : files | std::views::take(5)) {
            std::println("  {}", file);
        }
    }

    // Async mirrors info
    std::println("\nGetting mirror countries (async)...");
    auto countries = co_await db.get_mirrors_countries_async();
    std::println("Available mirror countries: {}", countries.size());

    auto chosen = co_await db.get_mirrors_choosen_country_async();
    std::println("Current mirror country: {}", chosen.empty() ? "default" : chosen);

    co_return;
}

// ============================================================================
// Example: Config usage
// ============================================================================

void example_config_usage()
{
    std::println("\n=== Config Usage ===\n");

    // Config is already initialized by Database::initialize() in main()
    auto result = Config::instance();
    if (!result) {
        std::println("Error: Config not initialized");
        return;
    }
    auto& config = result.value().get();

    std::println("Configuration:");
    std::println("  Config path: {}", config.conf_path());
    std::println("  DB path: {}", config.db_path());
    std::println("  Refresh period: {} hours", config.refresh_period());
    std::println("  Max parallel downloads: {}", config.max_parallel_downloads());
    std::println("  Recurse: {}", config.recurse());
    std::println("  Check space: {}", config.checkspace());
    std::println("  Enable downgrade: {}", config.enable_downgrade());

    std::println("\nSupport flags:");
    std::println("  AppStream: {}", config.support_appstream());
    std::println("  AUR: {}", config.support_aur());
    std::println("  Flatpak: {}", config.support_flatpak());
    std::println("  Snap: {}", config.support_snap());

    std::println("\nIgnored packages:");
    for (const auto& pkg : config.ignorepkgs()) {
        std::println("  - {}", pkg);
    }
}

// ============================================================================
// Example: Transaction signals usage (dry-run mode)
// ============================================================================

Task<void> example_transaction_signals()
{
    std::println("\n=== Transaction Signals Usage ===\n");

    auto result = Database::instance();
    if (!result) {
        std::println("Error: Database not initialized");
        co_return;
    }

    auto& db = result.value().get();

    // Create a transaction
    Transaction txn(db);

    // Enable dry-run mode (no actual changes will be made)
    txn.set_dry_run(true);

    // Connect to signals - this is the new clean API!
    // Each signal is a member you can directly .connect() to
    
    txn.signal_start_preparing.connect([]() {
        std::println("[Signal] Start preparing...");
    });

    txn.signal_stop_preparing.connect([]() {
        std::println("[Signal] Stop preparing");
    });

    txn.signal_start_downloading.connect([]() {
        std::println("[Signal] Start downloading...");
    });

    txn.signal_stop_downloading.connect([]() {
        std::println("[Signal] Stop downloading");
    });

    txn.signal_emit_action.connect([](const std::string& action) {
        std::println("[Signal] Action: {}", action);
    });

    txn.signal_emit_action_progress.connect(
        [](const std::string& action, const std::string& status, double progress) {
            std::println("[Signal] Progress: {} - {} ({:.1f}%)", action, status, progress * 100);
        });

    txn.signal_emit_download_progress.connect(
        [](const std::string& filename, const std::string& status, double progress) {
            std::println("[Signal] Download: {} - {} ({:.1f}%)", filename, status, progress * 100);
        });

    txn.signal_emit_warning.connect([](const std::string& warning) {
        std::println("[Signal] Warning: {}", warning);
    });

    txn.signal_emit_error.connect(
        [](const std::string& message, const std::vector<std::string>& details) {
            std::println("[Signal] Error: {}", message);
            for (const auto& detail : details) {
                std::println("         - {}", detail);
            }
        });

    // Queue a package for installation (dry-run, won't actually install)
    std::println("Queueing 'htop' for installation (dry-run mode)...");
    txn.add_pkg_to_install("htop");

    // Run the transaction
    std::println("Running transaction...\n");
    bool success = co_await txn.run_async();

    std::println("\nTransaction completed: {}", success ? "success" : "failed");

    co_return;
}

// ============================================================================
// Main
// ============================================================================

int main()
{
    std::println("pamac Library Example\n");

    // 1. Initialize Config singleton
    auto config_status = Config::initialize("/etc/pamac.conf");
    if (config_status != ConfigStatus::Ok) {
        std::println("Failed to initialize config");
        return 1;
    }

    // 2. Config usage (demonstrate Config API)
    example_config_usage();

    // 3. Initialize Database from Config
    auto& config = Config::instance().value().get();
    auto db_status = Database::initialize(config);
    if (db_status != DatabaseStatus::Ok) {
        std::println("Failed to initialize database");
        return 1;
    }

    // 4. Synchronous usage
    example_sync_usage();

    // 5. Asynchronous usage
    auto task = example_async_usage();
    task.wait();

    // 6. Transaction signals usage
    auto txn_task = example_transaction_signals();
    txn_task.wait();

    std::println("\nDone!");
    return 0;
}
