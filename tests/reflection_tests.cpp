/**
 * @file tests/reflection_tests.cpp
 * @brief Native reflection and wire-schema regression tests.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

#include <cstdint>
#include <optional>
#include <vector>
#include <stdexcept>
#include <string>
#include <string_view>

#if defined(KAVENEGAR_TEST_HEADERS)
#include <kavenegar/client.hpp>
#else
import kavenegar.sdk;
#endif

namespace {

auto check(bool condition) -> void
{
    if (!condition) {
        throw std::runtime_error{"Reflection mapping contract failed"};
    }
}

}

int main()
{
    using kavenegar::sdk::Client;
    using kavenegar::sdk::HttpResponse;
    using kavenegar::sdk::Request;
    using kavenegar::sdk::TransportResult;

    Request captured{};
    std::string body{R"({"return":{"status":200,"message":"ok"},"entries":[]})"};
    const Client client{"TEST_KEY", [&](const Request& request) -> TransportResult {
                            captured = request;
                            return HttpResponse{200, body};
                        }};

    check(client
              .send(
                  "1",
                  "سلام",
                  {.sender = "100",
                   .date = 42,
                   .localId = "5",
                   .tag = "t",
                   .policy = "p",
                   .type = 0,
                   .hide = false,
                   .mediaId = "m"})
              .has_value());
    for (const std::string_view field :
         {"sender=100",
          "date=42",
          "localid=5",
          "tag=t",
          "policy=p",
          "type=0",
          "hide=0",
          "mediaid=m"}) {
        check(captured.form.find(field) != std::string::npos);
    }
    check(client
              .verify(
                  "1",
                  "2",
                  "t",
                  {.token2 = "x",
                   .token3 = "y",
                   .token10 = "z",
                   .token20 = "w",
                   .type = "sms",
                   .tag = "test"})
              .has_value());
    for (const std::string_view field :
         {"token2=x", "token3=y", "token10=z", "token20=w", "type=sms", "tag=test"}) {
        check(captured.form.find(field) != std::string::npos);
    }
    body =
        R"({"return":{"status":200,"message":"ok"},"entries":{"remaincredit":0,"expiredate":99,"type":"master"}})";
    auto account = client.accountInfo();
    check(account.has_value());
    const auto decodedAccount = kavenegar::sdk::decodeAccount(*account);
    check(
        decodedAccount && decodedAccount->remainingCredit == 0 &&
        decodedAccount->expiryDate == 99 && decodedAccount->type == "master");
    body =
        R"({"return":{"status":200,"message":"ok"},"entries":{"remaincredit":null,"expiredate":99,"type":"master"}})";
    account = client.accountInfo();
    check(account && !kavenegar::sdk::decodeAccount(*account));
    body =
        R"({"return":{"status":200,"message":"ok"},"entries":[{"messageid":4294967296,"message":"سلام","status":0,"statustext":"queued","sender":"100","receptor":"1","date":2,"cost":0}]})";
    auto messages = client.latestOutbox();
    check(messages.has_value());
    const auto decodedMessages = kavenegar::sdk::decodeMessages(*messages);
    check(decodedMessages && decodedMessages->size() == 1);
    const auto& message = decodedMessages->front();
    check(
        message.messageId == 4294967296LL && message.text == "سلام" && message.status == 0 &&
        message.statusText == "queued" && message.sender == "100" && message.receptor == "1" &&
        message.date == 2 && message.cost == 0);
    for (const std::string_view entry :
         {R"({"messageid":1,"message":null})", R"({"messageid":1,"futureField":true})"}) {
        body = std::string{R"({"return":{"status":200,"message":"ok"},"entries":[)"} +
               std::string{entry} + "]}";
        messages = client.latestOutbox();
        check(messages && kavenegar::sdk::decodeMessages(*messages).has_value());
    }
    for (const std::string_view entry :
         {R"({"messageid":"1"})",
          R"({"messageid":0})",
          R"({"messageid":1,"cost":"0"})",
          R"({"messageid":null})"}) {
        body = std::string{R"({"return":{"status":200,"message":"ok"},"entries":[)"} +
               std::string{entry} + "]}";
        messages = client.latestOutbox();
        check(messages && !kavenegar::sdk::decodeMessages(*messages));
    }
}
