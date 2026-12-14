/**
 * @file tests/consumers/module_peer.cpp
 * @brief Import-and-wrapper translation unit for cross-unit ownership verification.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

import kavenegar.sdk;

#include <kavenegar/client.hpp>

auto moduleRoundTrip(const kavenegar::sdk::Client& client) -> kavenegar::sdk::Result
{
    return client.accountInfo();
}
