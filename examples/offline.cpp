/**
 * @file examples/offline.cpp
 * @brief Offline SMS, verification, batch, status and account examples.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

#include <array>
#include <cstdint>
#include <iostream>
#include <string>

import kavenegar.sdk;

auto main() -> int
{
    using namespace kavenegar::sdk;

    const Client client{"DEMO_KEY", [](const Request& request) -> TransportResult {
                            if (request.url.find("/account/info.json") != std::string::npos) {
                                return HttpResponse{
                                    200,
                                    R"({"return":{"status":200,"message":"ok"},"entries":{"remaincredit":1000,"expiredate":2000000000,"type":"master"}})"};
                            }
                            return HttpResponse{
                                200,
                                R"({"return":{"status":200,"message":"ok"},"entries":[{"messageid":42,"status":1}]})"};
                        }};

    SendOptions sendOptions{};
    sendOptions.sender = "100";
    sendOptions.localId = "101";
    const auto sent = client.send("09120000000", "سلام", sendOptions);
    if (!sent) {
        return 1;
    }
    const auto messages = decodeMessages(*sent);
    if (!messages || messages->empty()) {
        return 2;
    }

    VerifyOptions verifyOptions{};
    verifyOptions.type = "sms";
    if (!client.verify("09120000000", "123456", "login", verifyOptions)) {
        return 3;
    }

    const std::array batch{
        Sms{"09120000000", "100", "First"},
        Sms{"09120000001", "100", "Second"}};
    BatchOptions batchOptions{};
    batchOptions.localMessageIds = {201, 202};
    if (!client.sendArray(batch, batchOptions)) {
        return 4;
    }

    const std::array<std::int64_t, 1> ids{messages->front().messageId};
    if (!client.status(ids)) {
        return 5;
    }
    const auto account = client.accountInfo();
    if (!account) {
        return 6;
    }
    const auto details = decodeAccount(*account);
    if (!details || details->remainingCredit != 1000) {
        return 7;
    }

    const auto invalid = client.send("", "Invalid recipient");
    if (invalid || invalid.error().kind != ErrorKind::InvalidInput) {
        return 8;
    }
    std::cout << "Offline SMS, OTP, batch, status and account examples passed.\n";
    return 0;
}
