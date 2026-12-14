/**
 * @file src/kavenegar/transport/transport.cppm
 * @brief Raw HTTP exchange contracts and injectable synchronous transport.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

module;

#include <cstddef>
#include <expected>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

/**
 * @module kavenegar.transport
 * @brief Raw HTTP exchange contracts and injectable synchronous transport.
 */
export module kavenegar.transport;

export import kavenegar.model;

export namespace kavenegar::transport {

using model::Upload;

/** @brief Re-export of the shared HTTP method contract. */
using model::Method;

/** HTTP request; the URL and body are sensitive and must not be logged. */
struct Request {
    /** @brief HTTP verb. */
    Method method{Method::Post};
    /** @brief Complete HTTPS URL; contains credentials. */
    std::string url;
    /** @brief Encoded body for non-multipart POST. */
    std::string form;
    /** @brief Owned media bytes for multipart requests. */
    std::optional<Upload> upload;
    /** @brief Whether multipart encoding is required. */
    bool multipart{};
    /** @brief Unencoded named text parts. */
    std::vector<std::pair<std::string, std::string>> multipartFields;
};

/** Raw HTTP response before service-envelope validation. */
struct HttpResponse {
    /** @brief HTTP or delivery status according to the enclosing record. */
    long status{};
    /** @brief Owned response bytes; may contain private data. */
    std::string body;
};

/** Transport success only means an HTTP exchange completed. */
using TransportResult = std::expected<HttpResponse, model::Error>;

/** Synchronous injectable transport; the request reference must not escape. */
using Transport = std::function<TransportResult(const Request&)>;

/**
 * @brief Performs one bounded HTTPS exchange using libcurl.
 * @param request Borrowed request; not retained.
 * @return Raw HTTP response or transport error.
 * @details TLS peer and hostname validation are mandatory. No redirects or automatic retry.
 * @warning A failed exchange may already have reached the service.
 */
[[nodiscard]] auto curlTransport(const Request& request) -> TransportResult;

}
