/**
 * @file src/kavenegar/model/model.cppm
 * @brief Domain records, service error contracts, and reflected REST schemas.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

module;

#include <kavenegar/model.hpp>

/**
 * @module kavenegar.model
 * @brief Re-exports the canonical global-module public declarations.
 * @details No public entity is redeclared as a named-module-owned entity.
 */
export module kavenegar.model;

export import kavenegar.json;

export namespace kavenegar::model {

using ::kavenegar::model::ErrorKind;
using ::kavenegar::model::Error;
using ::kavenegar::model::JsonValue;
using ::kavenegar::model::JsonType;
using ::kavenegar::model::Response;
using ::kavenegar::model::Upload;
using ::kavenegar::model::Result;
using ::kavenegar::model::Parameters;
using ::kavenegar::model::Method;
using ::kavenegar::model::Endpoint;
using ::kavenegar::model::SendOptions;
using ::kavenegar::model::Sms;
using ::kavenegar::model::BatchOptions;
using ::kavenegar::model::VerifyOptions;
using ::kavenegar::model::Message;
using ::kavenegar::model::Account;

}

export namespace kavenegar::model::schema {

using ::kavenegar::model::schema::WireName;
using ::kavenegar::model::schema::RouteSpec;

}
