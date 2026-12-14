/**
 * @file src/kavenegar/sdk/sdk.cppm
 * @brief Public client facade and operation contracts.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

module;

#include <kavenegar/client.hpp>

/**
 * @module kavenegar.sdk
 * @brief Re-exports the canonical global-module public declarations.
 * @details No public entity is redeclared as a named-module-owned entity.
 */
export module kavenegar.sdk;

export import kavenegar.model;
export import kavenegar.transport;

export namespace kavenegar::sdk {

namespace json = ::kavenegar::json;

using ::kavenegar::sdk::Account;

using ::kavenegar::sdk::BatchOptions;

using ::kavenegar::sdk::Client;

using ::kavenegar::sdk::decodeAccount;

using ::kavenegar::sdk::decodeMessages;

using ::kavenegar::sdk::Endpoint;

using ::kavenegar::sdk::Error;

using ::kavenegar::sdk::ErrorKind;

using ::kavenegar::sdk::HttpResponse;

using ::kavenegar::sdk::JsonType;

using ::kavenegar::sdk::JsonValue;

using ::kavenegar::sdk::Message;

using ::kavenegar::sdk::Method;

using ::kavenegar::sdk::Parameters;

using ::kavenegar::sdk::Request;

using ::kavenegar::sdk::Response;

using ::kavenegar::sdk::Result;

using ::kavenegar::sdk::SendOptions;

using ::kavenegar::sdk::Sms;

using ::kavenegar::sdk::Transport;

using ::kavenegar::sdk::TransportResult;

using ::kavenegar::sdk::Upload;

using ::kavenegar::sdk::VerifyOptions;

}
