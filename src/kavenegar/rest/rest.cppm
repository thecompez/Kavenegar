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

import kavenegar.compat;

export namespace kavenegar::rest {

/** Prepared wire request, or a recoverable validation error. */
using Prepared = std::expected<transport::Request, model::Error>;

/**
 * @brief Validates route parameters and builds a bounded HTTPS request.
 * @param endpoint Closed service route identifier.
 * @param parameters Borrowed unencoded fields; not retained.
 * @param apiKey Borrowed credential; never log the resulting URL.
 * @param overrideMethod Optional HTTP method override.
 * @return Owned request or local validation error; no network I/O occurs.
 * @throws std::bad_alloc If allocation fails.
 */
[[nodiscard]] auto prepare(model::Endpoint endpoint, const model::Parameters& parameters,
                           std::string_view apiKey,
                           std::optional<transport::Method> overrideMethod = {}) -> Prepared;

/**
 * @brief Validates and prepares a bounded multipart media request.
 * @param upload Owned filename, MIME type and payload transferred into the request.
 * @param apiKey Borrowed credential; not retained separately.
 * @return Owned multipart request or local validation error.
 * @throws std::bad_alloc If allocation fails.
 */
[[nodiscard]] auto prepareUpload(model::Upload upload, std::string_view apiKey) -> Prepared;

}
