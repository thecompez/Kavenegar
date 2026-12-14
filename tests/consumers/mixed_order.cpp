/**
 * @file tests/consumers/mixed_order.cpp
 * @brief Installed include-before-import type identity test.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

#include <concepts>
#include <kavenegar/client.hpp>

using HeaderClient = kavenegar::sdk::Client;

using HeaderResponse = kavenegar::sdk::Response;

import kavenegar.sdk;

static_assert(std::same_as<HeaderClient, kavenegar::sdk::Client>);
static_assert(std::same_as<HeaderResponse, kavenegar::sdk::Response>);

int main()
{
    const HeaderClient client{""};
    const auto result = client.accountInfo();
    return !result && result.error().kind == kavenegar::sdk::ErrorKind::InvalidInput ? 0 : 1;
}
