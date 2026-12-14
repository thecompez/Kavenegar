/**
 * @file src/kavenegar/transport/transport.cppm
 * @brief Raw HTTP exchange contracts and injectable synchronous transport.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

module;

#include <kavenegar/transport.hpp>

/**
 * @module kavenegar.transport
 * @brief Re-exports the canonical global-module public declarations.
 * @details No public entity is redeclared as a named-module-owned entity.
 */
export module kavenegar.transport;

export import kavenegar.model;

export namespace kavenegar::transport {

using ::kavenegar::transport::curlTransport;

using ::kavenegar::transport::HttpResponse;

using ::kavenegar::transport::Method;

using ::kavenegar::transport::Request;

using ::kavenegar::transport::Transport;

using ::kavenegar::transport::TransportResult;

using ::kavenegar::transport::Upload;

}
