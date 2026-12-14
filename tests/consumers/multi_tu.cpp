/**
 * @file tests/consumers/multi_tu.cpp
 * @brief Installed multi-translation-unit behavior and ownership test.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

#include <stdexcept>

import kavenegar.sdk;

auto moduleRoundTrip(const kavenegar::sdk::Client& client) -> kavenegar::sdk::Result;

int main()
{
    const kavenegar::sdk::Client client{
        "TEST_KEY", [](const kavenegar::sdk::Request&) -> kavenegar::sdk::TransportResult {
            return kavenegar::sdk::HttpResponse{
                200,
                R"({"return":{"status":200,"message":"ok"},"entries":{"remaincredit":1,"expiredate":2,"type":"master"}})"};
        }};
    const auto result = moduleRoundTrip(client);
    if (!result) {
        throw std::runtime_error{"Mixed consumer call failed"};
    }
    const auto account = kavenegar::sdk::decodeAccount(*result);
    if (!account || account->remainingCredit != 1) {
        throw std::runtime_error{"Mixed consumer ownership or value mismatch"};
    }
}
