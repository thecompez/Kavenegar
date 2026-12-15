/*!
 * @file        transport.cppm
 * @brief       This file is part of the Kavenegar C++ SDK.
 * @details     Defines raw HTTP requests, responses and the synchronous
 *              injectable transport contract. Transport completion does not
 *              imply service acceptance; envelope validation belongs to the codec.
 *
 * @author      <a href='https://github.com/thecompez'>Kambiz Asadzadeh</a>
 * @since       2.0.0
 * @copyright   Copyright (c) 2019 Kambiz Asadzadeh
 * @license     https://github.com/thecompez/Kavenegar/blob/main/LICENSE
 */

module;

#include <cstddef>
#include <expected>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

/*!
 * @module      kavenegar.transport
 * @brief       Canonical named-module owner of the transport API.
 */
export module kavenegar.transport;

export import kavenegar.model;

export namespace kavenegar::transport {

/*! @brief Shared owned multipart upload contract. */
using model::Upload;

/*! @brief Re-export of the shared HTTP method contract. */
using model::Method;

/*! HTTP request; the URL and body are sensitive and must not be logged. */
struct Request {
    /*! @brief HTTP verb. */
    Method method{Method::Post};
    /*! @brief Complete HTTPS URL; contains credentials. */
    std::string url;
    /*! @brief Encoded body for non-multipart POST. */
    std::string form;
    /*! @brief Owned media bytes for multipart requests. */
    std::optional<Upload> upload;
    /*! @brief Whether multipart encoding is required. */
    bool multipart{};
    /*! @brief Unencoded named text parts. */
    std::vector<std::pair<std::string, std::string>> multipartFields;
};

/*! Raw HTTP response before service-envelope validation. */
struct HttpResponse {
    /*! @brief HTTP response status before service-envelope validation. */
    long status{};
    /*! @brief Owned response bytes; may contain private data. */
    std::string body;
};

/*! Transport success only means an HTTP exchange completed. */
using TransportResult = std::expected<HttpResponse, model::Error>;

/*!
 * @brief       Synchronous injectable transport.
 * @details     The request is borrowed only during invocation; the returned result owns
 *              its bytes. A custom transport must be thread-safe if used concurrently.
 *              Exceptions propagate to the caller. Credentials and request data are sensitive.
 */
using Transport = std::function<TransportResult(const Request&)>;

/*!
 * @brief       Performs one bounded HTTPS exchange using libcurl.
 * @param       request Borrowed request; not retained.
 * @return      Owned raw HTTP response or recoverable transport error.
 * @details     TLS peer and hostname validation are mandatory. No redirects or automatic retry.
 * @warning     A failed exchange may already have reached the service.
 */
[[nodiscard]] auto curlTransport(const Request& request) -> TransportResult;

}
