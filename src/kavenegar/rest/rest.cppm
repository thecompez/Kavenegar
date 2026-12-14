/**
 * @file src/kavenegar/rest/rest.cppm
 * @brief Internal route preparation and multipart request contracts.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

module;

#include <expected>
#include <optional>
#include <string_view>

/**
 * @module kavenegar.rest
 * @brief Internal route preparation and multipart request contracts.
 */
export module kavenegar.rest;

import kavenegar.model;
import kavenegar.transport;

export namespace kavenegar::rest {

/** Prepared wire request, or a recoverable validation error. */
using Prepared = std::expected<transport::Request, model::Error>;

/** Validates route parameters and builds a bounded HTTPS request. */
[[nodiscard]] auto prepare(model::Endpoint endpoint, const model::Parameters& parameters,
                           std::string_view apiKey,
                           std::optional<transport::Method> overrideMethod = {}) -> Prepared;

/** Validates and prepares a bounded multipart media request. */
[[nodiscard]] auto prepareUpload(model::Upload upload, std::string_view apiKey) -> Prepared;

}
