/**
 * @file tests/sdk_tests.cpp
 * @brief Offline client operation and error-handling regression tests.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

#include <array>
#include <cstdint>
#include <expected>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#if defined(KAVENEGAR_TEST_HEADERS)
#include <kavenegar/client.hpp>
#else
import kavenegar.sdk;
#endif

namespace {

void check(bool condition)
{
    if (!condition) {
        throw std::runtime_error{"SDK contract assertion failed"};
    }
}
}

int main()
{
    using kavenegar::sdk::Client;
    using kavenegar::sdk::ErrorKind;
    using kavenegar::sdk::HttpResponse;
    using kavenegar::sdk::Method;
    using kavenegar::sdk::Request;
    using kavenegar::sdk::TransportResult;
    Request captured;
    int count{};
    const Client client{"TEST_KEY", [&](const Request& request) -> TransportResult {
                            ++count;
                            captured = request;
                            return HttpResponse{
                                200, R"({"return":{"status":200,"message":"ok"},"entries":[]})"};
                        }};
    check(client.send("09120000000", "سلام &+").has_value());
    check(captured.method == Method::Post);
    check(captured.url.ends_with("/sms/send.json"));
    check(captured.form == "receptor=09120000000&message=%D8%B3%D9%84%D8%A7%D9%85%20%26%2B");
    check(client.verify("09120000000", "123", "login", {.token10 = "a b"}).has_value());
    check(captured.url.ends_with("/verify/lookup.json"));
    check(captured.form.find("token10=a%20b") != std::string::npos);
    const std::array<std::int64_t, 2> ids{2147483648LL, 42};
    check(client.status(ids).has_value());
    check(captured.url.ends_with("/sms/status.json?messageid=2147483648%2C42"));
    check(captured.form.empty());
    check(client.accountInfo().has_value());
    check(captured.url.ends_with("/account/info.json"));
    check(count == 4);
    check(!client.send("", "x"));
    check(!client.verify("1", "", "login"));
    check(!client.status({}));
    const std::array<std::int64_t, 1> invalidId{-1};
    check(!client.status(invalidId));
    check(count == 4);
    const Client bad{"bad/key", [&](const Request&) -> TransportResult {
                         ++count;
                         return HttpResponse{200, {}};
                     }};
    check(!bad.accountInfo());
    check(count == 4);
    const Client rejected{"TEST_KEY", [](const Request&) -> TransportResult {
                              return HttpResponse{403, "denied"};
                          }};
    const auto denied = rejected.accountInfo();
    check(!denied && denied.error().kind == ErrorKind::Http && denied.error().code == 403);
    check(denied.error().responseBody == "denied");
    const Client disconnected{
        "TEST_KEY", [](const Request&) -> TransportResult {
            return std::unexpected(kavenegar::sdk::Error{ErrorKind::Transport, 28, "timeout", {}});
        }};
    const auto timeout = disconnected.accountInfo();
    check(!timeout && timeout.error().kind == ErrorKind::Transport);
    std::array<std::int64_t, 500> maxIds;
    maxIds.fill(1);
    check(client.status(maxIds).has_value());
    std::array<std::int64_t, 501> tooManyIds;
    tooManyIds.fill(1);
    check(!client.status(tooManyIds));
    std::string recipients{"1"};
    for (int i = 1; i < 200; ++i) {
        recipients += ",1";
    }
    check(client.send(recipients, "x", {.sender = "1000"}).has_value());
    check(client.send("1,2", "x", {.sender = "1000", .localId = "1,2"}).has_value());
    check(captured.form.find("sender=1000") != std::string::npos);
    check(captured.form.find("localid=1%2C2") != std::string::npos);
    check(!client.send(recipients + ",1", "x"));
    check(!client.send("1,,2", "x"));
}
