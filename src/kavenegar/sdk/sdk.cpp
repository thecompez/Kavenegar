/**
 * @file src/kavenegar/sdk/sdk.cpp
 * @brief Client orchestration and operation-specific request construction.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

#include <kavenegar/client.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

import kavenegar.codec;
import kavenegar.rest;

namespace kavenegar::sdk {

namespace {

[[nodiscard]] auto invalid(std::string message) -> Result
{
    return std::unexpected(Error{ErrorKind::InvalidInput, 0, std::move(message), {}, {}});
}

[[nodiscard]] auto joinIds(std::span<const std::int64_t> ids) -> std::string
{
    std::string joined;
    for (const auto id : ids) {
        if (!joined.empty()) {
            joined += ',';
        }
        joined += std::to_string(id);
    }
    return joined;
}

template <class Range, class Formatter>
[[nodiscard]] auto jsonArray(const Range& values, Formatter format) -> std::string
{
    std::string result{"["};
    bool first{true};
    for (const auto& value : values) {
        if (!first) {
            result += ',';
        }
        first = false;
        result += format(value);
    }
    result += ']';
    return result;
}

}

Client::Client(std::string apiKey, Transport exchange)
    : m_apiKey{std::move(apiKey)},
      m_transport(exchange ? std::move(exchange) : Transport{kavenegar::transport::curlTransport})
{
}

auto Client::execute(Endpoint endpoint, const Parameters& parameters, std::optional<Method> method)
    const -> Result
{
    auto request = rest::prepare(endpoint, parameters, m_apiKey, method);
    if (!request) {
        return std::unexpected(std::move(request.error()));
    }
    return codec::decodeEnvelope(m_transport(*request));
}

auto Client::invoke(Endpoint endpoint, const Parameters& parameters) const -> Result
{
    return execute(endpoint, parameters);
}

auto Client::send(
    std::string_view receptor,
    std::string_view message,
    const SendOptions& options,
    Method method) const -> Result
{
    Parameters fields{{"receptor", std::string{receptor}}, {"message", std::string{message}}};
    codec::appendOptions(fields, options);
    return execute(Endpoint::Send, fields, method);
}

auto Client::sendArray(std::span<const Sms> messages, const BatchOptions& options) const -> Result
{
    if (messages.empty() || messages.size() > 200 ||
        std::ranges::any_of(
            messages,
            [](const auto& sms) {
                return sms.receptor.empty() || sms.sender.empty() || sms.message.empty() ||
                       sms.receptor.find(',') != std::string::npos ||
                       !json::validUtf8(sms.receptor) || !json::validUtf8(sms.sender) ||
                       !json::validUtf8(sms.message);
            }) ||
        (!options.types.empty() && options.types.size() != messages.size()) ||
        (!options.localMessageIds.empty() && options.localMessageIds.size() != messages.size()) ||
        std::ranges::any_of(options.localMessageIds, [](auto id) {
            return id <= 0;
        })) {
        return invalid("Invalid SMS batch or mismatched parallel arrays");
    }
    Parameters fields{
        {"receptor",
         jsonArray(
             messages,
             [](const auto& sms) {
                 return json::quote(sms.receptor).value_or("");
             })},
        {"sender",
         jsonArray(
             messages,
             [](const auto& sms) {
                 return json::quote(sms.sender).value_or("");
             })},
        {"message", jsonArray(messages, [](const auto& sms) {
             return json::quote(sms.message).value_or("");
         })}};
    codec::appendOptions(fields, options);
    return invoke(Endpoint::SendArray, fields);
}

auto Client::verify(
    std::string_view receptor,
    std::string_view token,
    std::string_view templateName,
    const VerifyOptions& options) const -> Result
{
    Parameters fields{
        {"receptor", std::string{receptor}},
        {"token", std::string{token}},
        {"template", std::string{templateName}}};
    codec::appendOptions(fields, options);
    return invoke(Endpoint::VerifyLookup, fields);
}

auto Client::status(std::span<const std::int64_t> ids) const -> Result
{
    return ids.size() <= 500 ? invoke(Endpoint::Status, {{"messageid", joinIds(ids)}})
                             : invalid("Too many message IDs");
}

auto Client::statusByLocalId(std::span<const std::int64_t> ids) const -> Result
{
    return ids.size() <= 500 ? invoke(Endpoint::StatusByLocalId, {{"localid", joinIds(ids)}})
                             : invalid("Too many local IDs");
}

auto Client::select(std::span<const std::int64_t> ids) const -> Result
{
    return ids.size() <= 500 ? invoke(Endpoint::Select, {{"messageid", joinIds(ids)}})
                             : invalid("Too many message IDs");
}

auto Client::cancel(std::span<const std::int64_t> ids) const -> Result
{
    return ids.size() <= 500 ? invoke(Endpoint::Cancel, {{"messageid", joinIds(ids)}})
                             : invalid("Too many message IDs");
}

auto Client::accountInfo() const -> Result
{
    return invoke(Endpoint::AccountInfo);
}

auto Client::statusByReceptor(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::StatusByReceptor, parameters);
}

auto Client::selectOutbox(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::SelectOutbox, parameters);
}

auto Client::latestOutbox(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::LatestOutbox, parameters);
}

auto Client::countOutbox(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::CountOutbox, parameters);
}

auto Client::receive(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::Receive, parameters);
}

auto Client::inboxPaged(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::InboxPaged, parameters);
}

auto Client::blockedList(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::BlockedList, parameters);
}

auto Client::blockedAdd(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::BlockedAdd, parameters);
}

auto Client::blockedRemove(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::BlockedRemove, parameters);
}

auto Client::blockedExists(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::BlockedExists, parameters);
}

auto Client::countInbox(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::CountInbox, parameters);
}

auto Client::templateList(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::TemplateList, parameters);
}

auto Client::cloneTemplate(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::CloneTemplate, parameters);
}

auto Client::addTemplate(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::AddTemplate, parameters);
}

auto Client::updateTemplate(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::UpdateTemplate, parameters);
}

auto Client::getTemplate(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::GetTemplate, parameters);
}

auto Client::deleteTemplate(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::DeleteTemplate, parameters);
}

auto Client::makeTts(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::MakeTts, parameters);
}

auto Client::accountConfig(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::AccountConfig, parameters);
}

auto Client::mediaList(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::MediaList, parameters);
}

auto Client::mediaGet(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::MediaGet, parameters);
}

auto Client::mediaDelete(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::MediaDelete, parameters);
}

auto Client::getDate(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::GetDate, parameters);
}

auto Client::uploadMedia(Upload upload) const -> Result
{
    auto request = rest::prepareUpload(std::move(upload), m_apiKey);
    if (!request) {
        return std::unexpected(std::move(request.error()));
    }
    return codec::decodeEnvelope(m_transport(*request));
}

auto decodeMessages(const Response& response) -> std::expected<std::vector<Message>, Error>
{
    return codec::decodeMessages(response);
}

auto decodeAccount(const Response& response) -> std::expected<Account, Error>
{
    return codec::decodeAccount(response);
}

}
