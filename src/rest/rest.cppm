/*!
 * @file        rest.cppm
 * @brief       This file is part of the Kavenegar C++ SDK.
 * @details     Declares the private REST routing and request-validation boundary.
 *              Endpoint metadata comes from the reflected model contract.
 *              This interface is not part of the installed public API.
 *
 * @author      <a href='https://github.com/thecompez'>Kambiz Asadzadeh</a>
 * @since       2.0.0
 * @copyright   Copyright (c) 2019 Kambiz Asadzadeh
 * @license     https://github.com/thecompez/Kavenegar/blob/main/LICENSE
 */

module;

#include <expected>
#include <optional>
#include <string_view>

/*!
 * @module      kavenegar.rest
 * @brief       Internal route preparation and multipart request contracts.
 */
export module kavenegar.rest;

import kavenegar.transport;

export namespace kavenegar::rest {

/*! Prepared wire request, or a recoverable validation error. */
using Prepared = std::expected<transport::Request, model::Error>;

/*!
 * @brief       Validates route parameters and builds a bounded HTTPS request.
 * @param       endpoint Closed service route identifier.
 * @param       parameters Borrowed unencoded fields; not retained.
 * @param       apiKey Borrowed credential; never log the resulting URL.
 * @param       overrideMethod Optional HTTP method override.
 * @return      Owned request or local validation error; no network I/O occurs.
 * @throws      std::bad_alloc If allocation fails.
 */
[[nodiscard]] auto prepare(
    model::Endpoint endpoint,
    const model::Parameters& parameters,
    std::string_view apiKey,
    std::optional<transport::Method> overrideMethod = {}) -> Prepared;

/*!
 * @brief       Validates and prepares a bounded multipart media request.
 * @param       upload Owned filename, MIME type and payload transferred into the request.
 * @param       apiKey Borrowed credential; not retained separately.
 * @return      Owned multipart request or local validation error.
 * @throws      std::bad_alloc If allocation fails.
 */
[[nodiscard]] auto prepareUpload(model::Upload upload, std::string_view apiKey) -> Prepared;

}
