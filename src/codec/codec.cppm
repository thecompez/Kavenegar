/*!
 * @file        codec.cppm
 * @brief       This file is part of the Kavenegar C++ SDK.
 * @details     Declares the private reflected wire-mapping and envelope-decoding
 *              boundary. Validated responses are distinct from raw HTTP exchanges.
 *              This interface is not part of the installed public API.
 *
 * @author      <a href='https://github.com/thecompez'>Kambiz Asadzadeh</a>
 * @since       2.0.0
 * @copyright   Copyright (c) 2019 Kambiz Asadzadeh
 * @license     https://github.com/thecompez/Kavenegar/blob/main/LICENSE
 */

module;

#include <expected>
#include <vector>

/*!
 * @module      kavenegar.codec
 * @brief       Internal typed mapping and service response validation contracts.
 */
export module kavenegar.codec;

import kavenegar.transport;

export namespace kavenegar::codec {

/*!
 * @brief       Validates the HTTP/API envelope and preserves the bounded JSON entries.
 * @param       result Owned HTTP response or transport error, consumed by this call.
 * @return      Validated envelope or a transport, HTTP, protocol or API error.
 * @throws      std::bad_alloc If allocation fails.
 */
[[nodiscard]] auto decodeEnvelope(transport::TransportResult result) -> model::Result;

/*!
 * @brief       Maps message records by reflected member metadata.
 * @param       response Borrowed validated envelope.
 * @return      Owned message records or a protocol error; missing optional fields remain absent.
 * @throws      std::bad_alloc If allocation fails.
 */
[[nodiscard]] auto decodeMessages(const model::Response& response)
    -> std::expected<std::vector<model::Message>, model::Error>;

/*!
 * @brief       Maps account information by reflected member metadata.
 * @param       response Borrowed validated envelope.
 * @return      Owned account record or a protocol error.
 * @throws      std::bad_alloc If allocation fails.
 */
[[nodiscard]] auto decodeAccount(const model::Response& response)
    -> std::expected<model::Account, model::Error>;

/*!
 * @brief       Appends the present SMS options using compile-time field names.
 * @param       fields Destination fields, mutated by appending present values.
 * @param       options Borrowed options; not retained.
 * @throws      std::bad_alloc If allocation fails. Destination may contain a partial append.
 */
auto appendOptions(model::Parameters& fields, const model::SendOptions& options) -> void;

/*!
 * @brief       Appends the present batch options, including numeric JSON arrays.
 * @param       fields Destination fields, mutated by appending present values.
 * @param       options Borrowed options; not retained.
 * @throws      std::bad_alloc If allocation fails. Destination may contain a partial append.
 */
auto appendOptions(model::Parameters& fields, const model::BatchOptions& options) -> void;

/*!
 * @brief       Appends the present verification options using compile-time field names.
 * @param       fields Destination fields, mutated by appending present values.
 * @param       options Borrowed options; not retained.
 * @throws      std::bad_alloc If allocation fails. Destination may contain a partial append.
 */
auto appendOptions(model::Parameters& fields, const model::VerifyOptions& options) -> void;

}
