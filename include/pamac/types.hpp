// Copyright 2025 agrinev.
// SPDX-License-Identifier: GPL-3.0-only

/*
 * Common types and forward declarations for pamac library.
 */

#pragma once

#include <chrono>
#include <memory>

namespace pamac {

// Forward declarations
class Package;
class AlpmPackage;

// Pointer type aliases
using PackagePtr = std::shared_ptr<Package>;
using AlpmPackagePtr = std::shared_ptr<AlpmPackage>;

// Time alias
using time_point = std::chrono::system_clock::time_point;

} // namespace pamac
