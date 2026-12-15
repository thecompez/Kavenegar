/**
 * @file examples/live.cpp
 * @brief Explicit opt-in live account, SMS and OTP commands.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

#include <cstdlib>
#include <expected>
#include <iostream>
#include <string_view>

import kavenegar.sdk;

auto main(int argc, char* argv[]) -> int
{
    using namespace kavenegar::sdk;

    if (argc != 2) {
        std::cerr << "Usage: kavenegar_live account|send|verify\n";
        return 1;
    }
    const std::string_view command{argv[1]};
    if (command != "account" && command != "send" && command != "verify") {
        return 1;
    }
    const auto* key = std::getenv("KAVENEGAR_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set KAVENEGAR_API_KEY.\n";
        return 1;
    }
    const Client client{key};
    if (command == "account") {
        const auto result = client.accountInfo();
        if (!result) {
            std::cerr << "Account request failed.\n";
            return 2;
        }
        const auto account = decodeAccount(*result);
        if (!account) {
            return 3;
        }
        std::cout << "Remaining credit (IRR): " << account->remainingCredit << '\n';
        return 0;
    }

    const auto* recipient = std::getenv("KAVENEGAR_RECEPTOR");
    const auto* confirm = std::getenv("KAVENEGAR_CONFIRM_SEND");
    if (!recipient || !*recipient || !confirm || std::string_view{confirm} != "YES") {
        std::cerr << "Set recipient and KAVENEGAR_CONFIRM_SEND=YES for a chargeable request.\n";
        return 1;
    }

    Result result = std::unexpected(Error{ErrorKind::InvalidInput, 0, {}, {}, {}});
    if (command == "send") {
        const auto* message = std::getenv("KAVENEGAR_MESSAGE");
        if (!message || !*message) {
            return 1;
        }
        SendOptions options{};
        if (const auto* sender = std::getenv("KAVENEGAR_SENDER")) {
            options.sender = sender;
        }
        result = client.send(recipient, message, options);
    } else {
        const auto* token = std::getenv("KAVENEGAR_TOKEN");
        const auto* name = std::getenv("KAVENEGAR_TEMPLATE");
        if (!token || !*token || !name || !*name) {
            return 1;
        }
        result = client.verify(recipient, token, name);
    }
    if (!result) {
        std::cerr << "Request failed; do not retry blindly.\n";
        return 2;
    }
    std::cout << "Request accepted by service; delivery is not guaranteed.\n";
    return 0;
}
