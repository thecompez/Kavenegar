/**
 * @file tests/consumers/import_order.cpp
 * @brief Installed constituent-before-facade import type identity test.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

#include <concepts>

import kavenegar.model;
import kavenegar.transport;

using ModelResponse = kavenegar::model::Response;

import kavenegar.sdk;
import kavenegar;

static_assert(std::same_as<ModelResponse, kavenegar::sdk::Response>);

int main()
{
    const kavenegar::sdk::Client client{""};
    const auto result = client.accountInfo();
    return !result && result.error().kind == kavenegar::sdk::ErrorKind::InvalidInput ? 0 : 1;
}
