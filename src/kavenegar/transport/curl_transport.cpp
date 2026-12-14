/**
 * @file src/kavenegar/transport/curl_transport.cpp
 * @brief RAII-based libcurl HTTPS transport implementation.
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
#include <vector>
#include <cstdint>
#include <span>
#include <string_view>
#include <memory>
#include <string>
#include <utility>
#include <curl/curl.h>

module kavenegar.transport;

namespace kavenegar::transport {

using model::Error;
using model::ErrorKind;

namespace {

constexpr std::size_t maxBodySize{8 * 1024 * 1024};

[[nodiscard]] auto transportError(long code, std::string message) -> TransportResult
{
    return std::unexpected(Error{ErrorKind::Transport, code, std::move(message), {}, {}});
}

struct CurlRuntime final {
    CURLcode status{curl_global_init(CURL_GLOBAL_DEFAULT)};
    CurlRuntime() = default;
    CurlRuntime(const CurlRuntime&) = delete;
    auto operator=(const CurlRuntime&) -> CurlRuntime& = delete;
    ~CurlRuntime() noexcept
    {
        if (status == CURLE_OK) {
            curl_global_cleanup();
        }
    }
};

// Never propagate a C++ exception through the C callback boundary.
auto appendBody(char* data, std::size_t size, std::size_t count, void* context) noexcept
    -> std::size_t
{
    auto& body = *static_cast<std::string*>(context);
    if (body.size() > maxBodySize ||
        (size != 0 && count > (maxBodySize - body.size()) / size)) {
        return 0;
    }
    const auto bytes = size * count;
    try {
        body.append(data, bytes);
        return bytes;
    } catch (...) {
        return 0;
    }
}

}

[[nodiscard]] auto curlTransport(const Request& request) -> TransportResult
{
    static const CurlRuntime runtime;
    if (runtime.status != CURLE_OK) {
        return transportError(runtime.status, "libcurl initialization failed");
    }
    const std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> handle{
        curl_easy_init(), &curl_easy_cleanup};
    if (!handle) {
        return transportError(0, "Cannot allocate HTTP handle");
    }
    HttpResponse response;
    const auto setup = [&](auto option, auto value) {
        return curl_easy_setopt(handle.get(), option, value) == CURLE_OK;
    };
    if (!setup(CURLOPT_URL, request.url.c_str()) ||
        !setup(CURLOPT_NOSIGNAL, 1L) ||
        !setup(CURLOPT_CONNECTTIMEOUT_MS, 5000L) ||
        !setup(CURLOPT_TIMEOUT_MS, 30000L) ||
        !setup(CURLOPT_SSL_VERIFYPEER, 1L) ||
        !setup(CURLOPT_SSL_VERIFYHOST, 2L) ||
        !setup(CURLOPT_FOLLOWLOCATION, 0L) ||
        !setup(CURLOPT_PROTOCOLS_STR, "https") ||
        !setup(CURLOPT_VERBOSE, 0L) ||
        !setup(CURLOPT_WRITEFUNCTION, &appendBody) ||
        !setup(CURLOPT_WRITEDATA, &response.body)) {
        return transportError(0, "Cannot configure HTTP request");
    }
    std::unique_ptr<curl_mime, decltype(&curl_mime_free)> mime{nullptr, &curl_mime_free};
    if (request.multipart || request.upload) {
        mime.reset(curl_mime_init(handle.get()));
        if (!mime) {
            return transportError(0, "Cannot allocate multipart request");
        }
        for (const auto& [name, value] : request.multipartFields) {
            auto* part = curl_mime_addpart(mime.get());
            if (!part || curl_mime_name(part, name.c_str()) != CURLE_OK ||
                curl_mime_data(part, value.data(), value.size()) != CURLE_OK) {
                return transportError(0, "Cannot configure multipart field");
            }
        }
        if (request.upload) {
            const auto& file = *request.upload;
            auto* part = curl_mime_addpart(mime.get());
            if (!part || curl_mime_name(part, "File") != CURLE_OK ||
                curl_mime_filename(part, file.filename.c_str()) != CURLE_OK ||
                curl_mime_type(part, file.mimeType.c_str()) != CURLE_OK ||
                curl_mime_data(part, reinterpret_cast<const char*>(file.bytes.data()),
                               file.bytes.size()) != CURLE_OK) {
                return transportError(0, "Cannot configure media upload");
            }
        }
        if (!setup(CURLOPT_MIMEPOST, mime.get())) {
            return transportError(0, "Cannot configure multipart POST");
        }
    } else if (request.method == Method::Post) {
        if (!setup(CURLOPT_POST, 1L) ||
            !setup(CURLOPT_POSTFIELDS, request.form.c_str()) ||
            !setup(CURLOPT_POSTFIELDSIZE_LARGE, static_cast<curl_off_t>(request.form.size()))) {
            return transportError(0, "Cannot configure POST request");
        }
    } else if (request.method == Method::Delete &&
               !setup(CURLOPT_CUSTOMREQUEST, "DELETE")) {
        return transportError(0, "Cannot configure DELETE request");
    }
    const auto code = curl_easy_perform(handle.get());
    if (code != CURLE_OK) {
        return transportError(code, curl_easy_strerror(code));
    }
    const auto info = curl_easy_getinfo(handle.get(), CURLINFO_RESPONSE_CODE, &response.status);
    if (info != CURLE_OK) {
        return transportError(info, "Cannot read HTTP status");
    }
    return response;
}

}
