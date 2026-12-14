/**
 * @file tests/rest_tests.cpp
 * @brief Offline REST route, request, and validation contracts.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <functional>
#include <memory>
#include <optional>
#include <source_location>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#if defined(KAVENEGAR_TEST_HEADERS)
#include <kavenegar/client.hpp>
#else
import kavenegar.sdk;
#endif

namespace {

void check(bool condition, std::source_location location = std::source_location::current())
{
    if (!condition) {
        throw std::runtime_error{
            std::string{location.file_name()} + ":" + std::to_string(location.line())};
    }
}

}

int main()
{
    using kavenegar::sdk::Client;
    using kavenegar::sdk::Endpoint;
    using kavenegar::sdk::ErrorKind;
    using kavenegar::sdk::HttpResponse;
    using kavenegar::sdk::JsonType;
    using kavenegar::sdk::JsonValue;
    using kavenegar::sdk::Method;
    using kavenegar::sdk::Parameters;
    using kavenegar::sdk::Request;
    using kavenegar::sdk::Sms;
    using kavenegar::sdk::TransportResult;
    using kavenegar::sdk::Upload;
    Request captured;
    int count{};
    std::string body{R"({"return":{"status":200,"message":"ok"},"entries":[]})"};
    long http{200};
    const Client client{"TEST_KEY", [&](const Request& request) -> TransportResult {
                            ++count;
                            captured = request;
                            return HttpResponse{http, body};
                        }};

    struct Case {
        Endpoint endpoint;
        std::string_view path;
        Method method;
        Parameters parameters;
    };

    const std::vector<Case> cases{
        {Endpoint::Send, "sms/send", Method::Post, {{"receptor", "1"}, {"message", "x"}}},
        {Endpoint::SendArray,
         "sms/sendarray",
         Method::Post,
         {{"receptor", R"(["1"])"}, {"sender", R"(["2"])"}, {"message", R"(["x"])"}}},
        {Endpoint::Status, "sms/status", Method::Get, {{"messageid", "1"}}},
        {Endpoint::StatusByLocalId, "sms/statuslocalmessageid", Method::Get, {{"localid", "1"}}},
        {Endpoint::StatusByReceptor,
         "sms/statusbyreceptor",
         Method::Get,
         {{"receptor", "1"}, {"startdate", "1"}}},
        {Endpoint::Select, "sms/select", Method::Get, {{"messageid", "1"}}},
        {Endpoint::SelectOutbox, "sms/selectoutbox", Method::Get, {{"startdate", "1"}}},
        {Endpoint::LatestOutbox, "sms/latestoutbox", Method::Get, {{"pagesize", "500"}}},
        {Endpoint::CountOutbox, "sms/countoutbox", Method::Get, {{"startdate", "1"}}},
        {Endpoint::Cancel, "sms/cancel", Method::Post, {{"messageid", "1"}}},
        {Endpoint::Receive, "sms/receive", Method::Get, {{"linenumber", "1"}, {"isread", "0"}}},
        {Endpoint::InboxPaged,
         "sms/inboxpaged",
         Method::Get,
         {{"linenumber", "1"}, {"isread", "1"}, {"pagenumber", "2"}}},
        {Endpoint::BlockedList, "line/blocked/list", Method::Get, {{"linenumber", "1"}}},
        {Endpoint::BlockedAdd,
         "line/blocked/add",
         Method::Post,
         {{"linenumber", "1"}, {"receptor", "2"}}},
        {Endpoint::BlockedRemove,
         "line/blocked/remove",
         Method::Delete,
         {{"linenumber", "1"}, {"receptor", "2"}}},
        {Endpoint::BlockedExists,
         "line/blocked/exists",
         Method::Get,
         {{"linenumber", "1"}, {"receptor", "2"}}},
        {Endpoint::CountInbox, "sms/countinbox", Method::Get, {{"startdate", "1"}}},
        {Endpoint::VerifyLookup,
         "verify/lookup",
         Method::Post,
         {{"receptor", "1"}, {"token", "2"}, {"template", "test"}}},
        {Endpoint::TemplateList, "verify/templatelist", Method::Get, {{"page", "1"}}},
        {Endpoint::CloneTemplate,
         "verify/clonetemplate",
         Method::Get,
         {{"sourceTemplateId", "1"}, {"newTemplateName", "test"}}},
        {Endpoint::AddTemplate,
         "verify/addtemplate",
         Method::Get,
         {{"sourceType", "0"},
          {"sendMethod", "1"},
          {"name", "test"},
          {"sourceUrl", "https://example.com"},
          {"sourceName", "Example"}}},
        {Endpoint::UpdateTemplate,
         "verify/updatetemplate",
         Method::Get,
         {{"templateId", "1"}, {"sourceType", "0"}, {"sendMethod", "1"}, {"name", "test"}}},
        {Endpoint::GetTemplate, "verify/gettemplate", Method::Get, {{"id", "1"}}},
        {Endpoint::DeleteTemplate, "verify/deletetemplate", Method::Get, {{"id", "1"}}},
        {Endpoint::MakeTts, "call/maketts", Method::Post, {{"receptor", "1"}, {"message", "x"}}},
        {Endpoint::AccountInfo, "account/info", Method::Get, {}},
        {Endpoint::AccountConfig, "account/config", Method::Get, {}},
        {Endpoint::MediaList, "media/list", Method::Get, {{"page", "1"}, {"size", "50"}}},
        {Endpoint::MediaGet, "media/get", Method::Get, {{"id", "1"}}},
        {Endpoint::MediaDelete, "media/delete", Method::Delete, {{"id", "1"}}},
        {Endpoint::GetDate, "utils/getdate", Method::Get, {}}};
    for (const auto& route : cases) {
        const auto result = client.invoke(route.endpoint, route.parameters);
        check(result && result->apiStatus == 200);
        const auto expected =
            "https://api.kavenegar.com/v1/TEST_KEY/" + std::string{route.path} + ".json";
        check(captured.url == expected || captured.url.starts_with(expected + "?"));
        check(captured.method == route.method);
        if (route.endpoint == Endpoint::BlockedAdd) {
            check(captured.multipart && captured.multipartFields == route.parameters);
        } else if (route.method == Method::Post) {
            check(!captured.form.empty());
        } else {
            check(captured.form.empty());
            check(route.parameters.empty() || captured.url.contains('?'));
        }
    }
    check(count == 31);
    check(client.uploadMedia(Upload{"a.jpg", "image/jpeg", {std::byte{0}, std::byte{1}}})
              .has_value());
    check(captured.multipart && captured.upload && captured.upload->bytes.size() == 2);
    check(captured.url.ends_with("media/upload.json") && captured.method == Method::Post);
    check(client.accountConfig({{"debugmode", "enabled"}}).has_value());
    check(captured.method == Method::Post && captured.form == "debugmode=enabled");
    check(client.send("1", "a&b", {.type = 0, .hide = false, .mediaId = "id"}, Method::Get)
              .has_value());
    check(captured.url.ends_with("?receptor=1&message=a%26b&type=0&hide=0&mediaid=id"));
    const std::array<Sms, 2> sms{{{"1", "2", "سلام \"&"}, {"3", "2", "x\ny"}}};
    const auto batch = client.sendArray(sms, {.types = {0, 1}, .localMessageIds = {1, 2}});
    check(batch.has_value());
    check(captured.form.contains("%5C%22%26") && captured.form.contains("%5Cu000a"));
    check(captured.form.contains("localmessageids=%5B1%2C2%5D"));
    const auto previousCount = count;
    check(!client.invoke(Endpoint::Status, {{"messageid", "0"}}));
    check(!client.invoke(Endpoint::Status, {{"messageid", "1"}, {"messageid", "2"}}));
    check(!client.invoke(Endpoint::MediaGet, {{"unknown", "x"}}));
    check(!client.cloneTemplate({{"newTemplateName", "x"}}));
    check(!client.latestOutbox({{"pagesize", "501"}}));
    check(!client.receive({{"linenumber", "1"}, {"isread", "2"}}));
    check(!client.send("1,2", "x", {.localId = "1"}));
    check(!client.sendArray(sms, {.types = {0}}));
    check(!client.invoke(
        Endpoint::SendArray, {{"receptor", "[]"}, {"sender", "[]"}, {"message", "[]"}}));
    check(!client.uploadMedia(Upload{"x.png", "image/png", {std::byte{1}}}));
    check(!client.uploadMedia(
        Upload{"a.jpg", "image/jpeg", std::vector<std::byte>(10 * 1024 * 1024 + 1)}));
    check(!client.send("1", std::string(1, static_cast<char>(0xff))));
    check(count == previousCount);
    body = R"({"return":{"status":418,"message":"credit"},"entries":null})";
    const auto apiError = client.accountInfo();
    check(!apiError && apiError.error().kind == ErrorKind::Api && apiError.error().code == 418);
    http = 403;
    const auto httpError = client.accountInfo();
    check(
        !httpError && httpError.error().kind == ErrorKind::Http &&
        httpError.error().apiStatus == 418);
    http = 200;
    for (const std::string_view malformed :
         {"{}",
          "[]",
          "{",
          R"({"return":{"status":"200","message":"ok"}})",
          R"({"return":{"status":200}})",
          R"({"return":{"status":200,"message":"ok"}} garbage)"}) {
        body = malformed;
        const auto result = client.accountInfo();
        check(!result && result.error().kind == ErrorKind::Protocol);
    }
    body = R"({"return":{"status":200,"message":")" + std::string(1, static_cast<char>(0xff)) +
           R"("}})";
    check(!client.accountInfo());
    body = std::string(8 * 1024 * 1024 + 1, 'x');
    check(!client.accountInfo());
    body =
        R"({"return":{"status":200,"message":"ok"},"entries":[{"messageid":4294967296,"message":"hi","status":10,"cost":50}],"metadata":{"totalcount":"1"}})";
    const auto messages = client.select(std::array<std::int64_t, 1>{1});
    check(messages.has_value());
    const auto decoded = kavenegar::sdk::decodeMessages(*messages);
    check(decoded && decoded->size() == 1 && decoded->front().messageId == 4294967296LL);
    check(decoded->front().cost == 50 && decoded->front().text == "hi");
    check(messages->metadata.get("totalcount")->asString() == "1");
    check(!messages->entries.at(1));
    JsonValue retained;
    {
        const auto temporary = client.accountInfo();
        retained = *temporary->entries.at(0);
    }
    check(retained.get("messageid")->asInteger() == 4294967296LL);
    body =
        R"({"return":{"status":200,"message":"ok"},"entries":{"remaincredit":12345,"expiredate":99,"type":"master","nil":null,"flag":true,"huge":18446744073709551615}})";
    const auto account = client.accountInfo();
    check(account && kavenegar::sdk::decodeAccount(*account)->remainingCredit == 12345);
    check(account->entries.get("nil")->type() == JsonType::Null && !account->entries.get("absent"));
    check(
        account->entries.get("flag")->asBoolean() == true &&
        !account->entries.get("huge")->asInteger());
    body = R"({"return":{"status":200,"message":"ok"},"entries":[{"messageid":1,"cost":"50"}]})";
    check(!kavenegar::sdk::decodeMessages(*client.status(std::array<std::int64_t, 1>{1})));
    body = R"({"return":{"status":200,"message":"ok"}})";
    check(client.deleteTemplate({{"id", "1"}})->entries.type() == JsonType::Null);
}
