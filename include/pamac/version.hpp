// Copyright 2025 agrinev.
// SPDX-License-Identifier: GPL-3.0-only

/*
 * Pamac version utility.
 */

#pragma once

#include <pamac.h>
#include <string>

namespace pamac {

/**
 * Get libpamac version string.
 * @return Version string (e.g., "11.7.4")
 */
inline std::string get_version()
{
    gchar* version = pamac_get_version();
    std::string result(version);
    g_free(version);
    return result;
}

} // namespace pamac
