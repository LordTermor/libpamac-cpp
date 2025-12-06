# libpamac-cpp

Partially LLM-generated modern C++23 bindings for [libpamac](https://github.com/manjaro/libpamac).

## Requirements

- C++23 compiler (GCC 13+ or Clang 17+)
- libpamac
- GLib 2.0, libsigc++ 3.0, libalpm, libsoup 3.0

## Features

- Header-only (default) or bundled static libpamac
- `co_await` support for all async operations via GLib integration
- `std::expected` for singleton access errors
- `std::optional` for nullable properties
- All GLib lists converted to `std::vector`
- libsigc++ signals for transaction events

## API Differences from libpamac

| libpamac (Vala) | GLib (C) | libpamac-cpp |
|-----------------|----------|--------------|
| `GenericArray<Package>` | `GPtrArray*` | `std::vector<std::shared_ptr<Package>>` |
| `GenericArray<string>` | `GPtrArray*` | `std::vector<std::string>` |
| `string?` | `gchar*` (nullable) | `std::optional<std::string>` |
| `DateTime?` | `GDateTime*` | `std::optional<std::chrono::time_point>` |
| `HashTable<string, GenericArray>` | `GHashTable*` | `std::unordered_map<std::string, std::vector<>>` |
| `async method()` | `_async()` + `_finish()` | `co_await method_async()` |
| GObject signals | `g_signal_connect()` | `sigc::signal` members |
| `new Config()` | `pamac_config_new()` | `Config::initialize()` + `Config::instance()` |
| `new Database()` | `pamac_database_new()` | `Database::initialize()` + `Database::instance()` |
| returns `null` | returns `NULL` | returns `std::expected<T, Error>` |

## Quick Start

```cpp
#include <pamac/config.hpp>
#include <pamac/database.hpp>
#include <pamac/transaction.hpp>

// Initialize singletons
Config::initialize("/etc/pamac.conf");
auto& config = Config::instance().value().get();

Database::initialize(config);
auto& db = Database::instance().value().get();

// Sync API
auto packages = db.search_pkgs("firefox");

// Async API (requires coroutine support)
auto updates = co_await db.get_updates_async();

// Transactions with signals
Transaction txn(db);
txn.signal_emit_action.connect([](const std::string& action) {
    std::println("Action: {}", action);
});
txn.add_pkg_to_install("htop");
co_await txn.run_async();
```

## Build

```bash
# Header-only (default, requires system libpamac)
cmake -B build
cmake --build build

# Bundled (embeds static libpamac)
cmake -B build -DPAMAC_CPP_BUNDLE_LIBPAMAC=ON
cmake --build build
```

## License

GPL-3.0-or-later (same as libpamac)
