module;

#include <cstddef>
#include <expected>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

export module kavenegar.transport;

export import kavenegar.model;

export namespace kavenegar::transport {

using model::Upload;

/** HTTP methods supported by the REST API. */
enum class Method {
    Get,
    Post,
    Delete
};

/** HTTP request; the URL and body are sensitive and must not be logged. */
struct Request {
    Method method{Method::Post};
    std::string url;
    std::string form;
    std::optional<Upload> upload;
    bool multipart{};
    std::vector<std::pair<std::string, std::string>> multipartFields;
};

/** Raw HTTP response before service-envelope validation. */
struct HttpResponse {
    long status{};
    std::string body;
};

/** Transport success only means an HTTP exchange completed. */
using TransportResult = std::expected<HttpResponse, model::Error>;

/** Synchronous injectable transport; the request reference must not escape. */
using Transport = std::function<TransportResult(const Request&)>;

/** Performs a bounded HTTPS exchange using libcurl. */
[[nodiscard]] auto curlTransport(const Request& request) -> TransportResult;

}
