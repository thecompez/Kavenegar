/**
 * @file tests/consumers/header_peer.cpp
 * @brief Textual translation unit for mixed consumer ownership verification.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

#include <kavenegar/client.hpp>

auto headerRoundTrip(const kavenegar::sdk::Client& client) -> kavenegar::sdk::Result
{
    return client.accountInfo();
}
