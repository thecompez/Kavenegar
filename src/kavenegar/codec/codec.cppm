/**
 * @file src/kavenegar/codec/codec.cppm
 * @brief Internal typed mapping and service response validation contracts.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

module;

#include <expected>
#include <vector>

/**
 * @module kavenegar.codec
 * @brief Internal typed mapping and service response validation contracts.
 */
export module kavenegar.codec;

import kavenegar.model;
import kavenegar.transport;

export namespace kavenegar::codec {

/** Validates the HTTP/API envelope and preserves the bounded JSON entries. */
[[nodiscard]] auto decodeEnvelope(transport::TransportResult result) -> model::Result;

/** Maps message records by reflected member metadata. */
[[nodiscard]] auto decodeMessages(const model::Response& response)
    -> std::expected<std::vector<model::Message>, model::Error>;

/** Maps account information by reflected member metadata. */
[[nodiscard]] auto decodeAccount(const model::Response& response)
    -> std::expected<model::Account, model::Error>;

/** Appends the present SMS options using compile-time field names. */
auto appendOptions(model::Parameters& fields, const model::SendOptions& options) -> void;

/** Appends the present batch options, including numeric JSON arrays. */
auto appendOptions(model::Parameters& fields, const model::BatchOptions& options) -> void;

/** Appends the present verification options using compile-time field names. */
auto appendOptions(model::Parameters& fields, const model::VerifyOptions& options) -> void;

}
