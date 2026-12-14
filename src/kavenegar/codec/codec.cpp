/**
 * @file src/kavenegar/codec/codec.cpp
 * @brief Native reflection mapping for service envelopes, records, and request options.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

module;

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <meta>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

module kavenegar.codec;

import kavenegar.transport;

namespace kavenegar::codec {

using model::Account;

using model::BatchOptions;

using model::Error;

using model::ErrorKind;

using model::JsonType;

using model::JsonValue;

using model::Message;

using model::Parameters;

using model::Response;

using model::Result;

using model::SendOptions;

using model::VerifyOptions;

namespace {

struct ApiEnvelope {
    std::int64_t status{};
    std::string message;
};

/**
 * @brief Resolves the protocol name attached to a model declaration.
 * @param member Reflection of a public aggregate member.
 * @return Native identifier or annotated name, in static storage.
 * @details Duplicate overrides are compile-time errors.
 */
consteval auto wireName(std::meta::info member) -> std::string_view
{
    const auto names = std::meta::annotations_of_with_type(member, ^^model::schema::WireName);
    if (names.empty()) {
        return std::meta::identifier_of(member);
    }
    if (names.size() != 1) {
        throw "A field must have at most one WireName annotation";
    }
    const auto name = std::meta::extract<model::schema::WireName>(names.front());
    return std::define_static_string(std::string_view{name.value});
}

/** @brief Rejects ambiguous or empty wire names before runtime. */
template <class T>
consteval auto uniqueWireNames() -> bool
{
    const auto members =
        std::meta::nonstatic_data_members_of(^^T, std::meta::access_context::unprivileged());
    for (std::size_t left{}; left < members.size(); ++left) {
        if (wireName(members[left]).empty()) {
            return false;
        }
        for (auto right = left + 1; right < members.size(); ++right) {
            if (wireName(members[left]) == wireName(members[right])) {
                return false;
            }
        }
    }
    return true;
}

[[nodiscard]] auto protocol(std::string message, long status = 0, std::string body = {}) -> Error
{
    return {ErrorKind::Protocol, status, std::move(message), std::move(body), {}};
}

template <class T>
struct OptionalTraits {
    static constexpr bool isOptional{false};
};

template <class T>
struct OptionalTraits<std::optional<T>> {
    static constexpr bool isOptional{true};
    using Value = T;
};

template <class T>
[[nodiscard]] auto readScalar(const JsonValue& value, std::string_view field)
    -> std::expected<T, Error>
{
    if constexpr (std::same_as<T, std::string>) {
        if (auto text = value.asString()) {
            return std::move(*text);
        }
    } else if constexpr (std::same_as<T, std::int64_t>) {
        if (auto number = value.asInteger()) {
            return *number;
        }
    } else {
        static_assert(std::same_as<T, void>, "Unsupported reflected JSON scalar type");
    }
    return std::unexpected(protocol("Invalid JSON field: " + std::string{field}));
}

/** @brief Decodes one aggregate, preserving absent optional fields. */
template <class T>
[[nodiscard]] auto decodeRecord(const JsonValue& object) -> std::expected<T, Error>
{
    static_assert(uniqueWireNames<T>(), "Duplicate reflected response field names");
    if (object.type() != JsonType::Object) {
        return std::unexpected(protocol("Expected a JSON object"));
    }
    T result{};
    template for (constexpr auto member :
                  std::define_static_array(std::meta::nonstatic_data_members_of(
                      ^^T, std::meta::access_context::unprivileged())))
    {
        constexpr auto key = wireName(member);
        using Field = std::remove_cvref_t<decltype(result.[:member:])>;
        const auto value = object.get(key);
        if constexpr (OptionalTraits<Field>::isOptional) {
            if (value && value->type() != JsonType::Null) {
                auto decoded = readScalar<typename OptionalTraits<Field>::Value>(*value, key);
                if (!decoded) {
                    return std::unexpected(std::move(decoded.error()));
                }
                result.[:member:] = std::move(*decoded);
            }
        } else {
            if (!value || value->type() == JsonType::Null) {
                return std::unexpected(protocol("Missing JSON field: " + std::string{key}));
            }
            auto decoded = readScalar<Field>(*value, key);
            if (!decoded) {
                return std::unexpected(std::move(decoded.error()));
            }
            result.[:member:] = std::move(*decoded);
        }
    }
    return result;
}

template <class T>
auto appendField(Parameters& fields, std::string_view name, const std::optional<T>& value) -> void
{
    if (!value) {
        return;
    }
    if constexpr (std::same_as<T, std::string>) {
        fields.emplace_back(name, *value);
    } else if constexpr (std::integral<T>) {
        fields.emplace_back(name, std::to_string(*value));
    } else {
        static_assert(std::same_as<T, void>, "Unsupported reflected form field");
    }
}

template <std::integral T>
auto appendField(Parameters& fields, std::string_view name, const std::vector<T>& values) -> void
{
    if (values.empty()) {
        return;
    }
    std::string array{"["};
    for (const auto value : values) {
        if (array.size() != 1) {
            array += ',';
        }
        array += std::to_string(value);
    }
    array += ']';
    fields.emplace_back(name, std::move(array));
}

/** @brief Serializes present options using reflected protocol names. */
template <class T>
auto appendRecord(Parameters& fields, const T& options) -> void
{
    static_assert(uniqueWireNames<T>(), "Duplicate reflected request field names");
    template for (constexpr auto member :
                  std::define_static_array(std::meta::nonstatic_data_members_of(
                      ^^T, std::meta::access_context::unprivileged())))
    {
        appendField(fields, wireName(member), options.[:member:]);
    }
}

}

auto decodeEnvelope(transport::TransportResult result) -> Result
{
    if (!result) {
        return std::unexpected(std::move(result.error()));
    }
    auto& http = *result;
    const auto root = json::parse(http.body);
    const auto envelope = root ? root->get("return") : std::nullopt;
    const auto decoded = envelope ? decodeRecord<ApiEnvelope>(*envelope)
                                  : std::expected<ApiEnvelope, Error>{
                                        std::unexpected(protocol("Missing response envelope"))};
    const auto status =
        decoded && decoded->status >= 0 && decoded->status <= std::numeric_limits<int>::max()
            ? std::optional{static_cast<int>(decoded->status)}
            : std::nullopt;
    if (http.status != 200) {
        return std::unexpected(Error{
            ErrorKind::Http,
            http.status,
            decoded ? decoded->message : "Kavenegar returned a non-200 HTTP status",
            std::move(http.body),
            status});
    }
    if (!status) {
        return std::unexpected(
            protocol("Malformed Kavenegar response envelope", http.status, std::move(http.body)));
    }
    if (*status != 200) {
        return std::unexpected(
            Error{ErrorKind::Api, *status, decoded->message, std::move(http.body), status});
    }
    return Response{
        http.status,
        std::move(http.body),
        *status,
        decoded->message,
        root->get("entries").value_or(JsonValue{}),
        root->get("metadata").value_or(JsonValue{})};
}

auto decodeMessages(const Response& response) -> std::expected<std::vector<Message>, Error>
{
    if (response.entries.type() != JsonType::Array) {
        return std::unexpected(protocol("Expected a message array"));
    }
    std::vector<Message> messages;
    messages.reserve(response.entries.size());
    for (std::size_t index{}; index < response.entries.size(); ++index) {
        const auto entry = response.entries.at(index);
        if (!entry) {
            return std::unexpected(protocol("Missing message record"));
        }
        auto decoded = decodeRecord<Message>(*entry);
        if (!decoded) {
            return std::unexpected(std::move(decoded.error()));
        }
        if (decoded->messageId <= 0) {
            return std::unexpected(protocol("Invalid message ID in response"));
        }
        messages.push_back(std::move(*decoded));
    }
    return messages;
}

auto decodeAccount(const Response& response) -> std::expected<Account, Error>
{
    return decodeRecord<Account>(response.entries);
}

auto appendOptions(Parameters& fields, const SendOptions& options) -> void
{
    appendRecord(fields, options);
}

auto appendOptions(Parameters& fields, const BatchOptions& options) -> void
{
    appendRecord(fields, options);
}

auto appendOptions(Parameters& fields, const VerifyOptions& options) -> void
{
    appendRecord(fields, options);
}

}
