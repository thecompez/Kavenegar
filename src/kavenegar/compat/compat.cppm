/**
 * @file src/kavenegar/compat/compat.cppm
 * @brief Private import bridge for the established global-module API.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

module;

#include <kavenegar/transport.hpp>

/**
 * @module kavenegar.compat
 * @brief Internal reachability bridge; does not own the re-exported entities.
 */
export module kavenegar.compat;

export namespace kavenegar::json {

using ::kavenegar::json::parse;

using ::kavenegar::json::quote;

using ::kavenegar::json::Type;

using ::kavenegar::json::validUtf8;

using ::kavenegar::json::Value;

}

export namespace kavenegar::model {

using ::kavenegar::model::Account;

using ::kavenegar::model::BatchOptions;

using ::kavenegar::model::Endpoint;

using ::kavenegar::model::Error;

using ::kavenegar::model::ErrorKind;

using ::kavenegar::model::JsonType;

using ::kavenegar::model::JsonValue;

using ::kavenegar::model::Message;

using ::kavenegar::model::Method;

using ::kavenegar::model::Parameters;

using ::kavenegar::model::Response;

using ::kavenegar::model::Result;

using ::kavenegar::model::SendOptions;

using ::kavenegar::model::Sms;

using ::kavenegar::model::Upload;

using ::kavenegar::model::VerifyOptions;

}

export namespace kavenegar::model::schema {

using ::kavenegar::model::schema::RouteSpec;

using ::kavenegar::model::schema::WireName;

}

export namespace kavenegar::transport {

using ::kavenegar::transport::curlTransport;

using ::kavenegar::transport::HttpResponse;

using ::kavenegar::transport::Method;

using ::kavenegar::transport::Request;

using ::kavenegar::transport::Transport;

using ::kavenegar::transport::TransportResult;

using ::kavenegar::transport::Upload;

}
