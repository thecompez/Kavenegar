module;
#include <cstddef>
#include <cstdint>
#include <expected>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <limits>
#include <curl/curl.h>
#include <boost/json.hpp>

module kavenegar.sdk;

namespace kavenegar::sdk {
namespace {

constexpr std::size_t maxBodySize{8 * 1024 * 1024};
constexpr std::size_t maxFormSize{8 * 1024 * 1024};

[[nodiscard]] auto invalid(std::string message) -> Result
{
    return std::unexpected(Error{ErrorKind::InvalidInput, 0, std::move(message), {}, {}});
}

[[nodiscard]] auto protocol(std::string message, long status = 0, std::string body = {}) -> Error
{
    return {ErrorKind::Protocol, status, std::move(message), std::move(body), {}};
}

[[nodiscard]] auto transportError(long code, std::string message) -> Result
{
    return std::unexpected(Error{ErrorKind::Transport, code, std::move(message), {}, {}});
}

[[nodiscard]] auto encode(std::string_view input) -> std::string
{
    constexpr std::string_view hex{"0123456789ABCDEF"};
    std::string result;
    for (const char value : input) {
        const auto byte = static_cast<unsigned char>(value);
        if ((byte >= 'a' && byte <= 'z') || (byte >= 'A' && byte <= 'Z') ||
            (byte >= '0' && byte <= '9') || byte == '-' || byte == '_' ||
            byte == '.' || byte == '~') {
            result += value;
        } else {
            result += '%';
            result += hex[byte >> 4];
            result += hex[byte & 15];
        }
    }
    return result;
}

[[nodiscard]] auto validKey(std::string_view key) -> bool
{
    return !key.empty() && key.size() <= 512 && std::ranges::all_of(key, [](char c) {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
               (c >= '0' && c <= '9') || c == '-' || c == '_';
    });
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

[[nodiscard]] auto curlTransport(const Request& request) -> Result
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
    Response response;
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

struct Route {
    Endpoint endpoint;
    std::string_view path;
    Method method;
    std::string_view required;
    std::string_view optional;
    bool multipart{};
};

constexpr std::array routes{
    Route{Endpoint::Send, "sms/send", Method::Post, "receptor message",
          "sender date type localid hide tag policy mediaid"},
    Route{Endpoint::SendArray, "sms/sendarray", Method::Post, "receptor sender message",
          "date type localmessageids hide tag policy mediaid"},
    Route{Endpoint::Status, "sms/status", Method::Get, "messageid", ""},
    Route{Endpoint::StatusByLocalId, "sms/statuslocalmessageid", Method::Get, "localid", ""},
    Route{Endpoint::StatusByReceptor, "sms/statusbyreceptor", Method::Get, "receptor startdate", "enddate"},
    Route{Endpoint::Select, "sms/select", Method::Get, "messageid", ""},
    Route{Endpoint::SelectOutbox, "sms/selectoutbox", Method::Get, "startdate", "enddate sender"},
    Route{Endpoint::LatestOutbox, "sms/latestoutbox", Method::Get, "", "pagesize sender"},
    Route{Endpoint::CountOutbox, "sms/countoutbox", Method::Get, "startdate", "enddate status"},
    Route{Endpoint::Cancel, "sms/cancel", Method::Post, "messageid", ""},
    Route{Endpoint::Receive, "sms/receive", Method::Get, "linenumber isread", ""},
    Route{Endpoint::InboxPaged, "sms/inboxpaged", Method::Get, "linenumber isread", "startdate enddate pagenumber"},
    Route{Endpoint::BlockedList, "line/blocked/list", Method::Get, "linenumber", "blockreason startdate pagenumber"},
    Route{Endpoint::BlockedAdd, "line/blocked/add", Method::Post, "linenumber receptor", "", true},
    Route{Endpoint::BlockedRemove, "line/blocked/remove", Method::Delete, "linenumber receptor", ""},
    Route{Endpoint::BlockedExists, "line/blocked/exists", Method::Get, "linenumber receptor", ""},
    Route{Endpoint::CountInbox, "sms/countinbox", Method::Get, "startdate", "enddate linenumber isread"},
    Route{Endpoint::VerifyLookup, "verify/lookup", Method::Post, "receptor token template", "token2 token3 token10 token20 type tag"},
    Route{Endpoint::TemplateList, "verify/templatelist", Method::Get, "", "page apiKey localId"},
    Route{Endpoint::CloneTemplate, "verify/clonetemplate", Method::Get, "newTemplateName", "sourceTemplateId sourceTemplateName apiKey localId"},
    Route{Endpoint::AddTemplate, "verify/addtemplate", Method::Get, "sourceType sendMethod name", "sourceUrl sourceName fallBackMethod primaryLineNumber secondaryLineNumber switchTTL textMessage voiceMessage apiKey localId"},
    Route{Endpoint::UpdateTemplate, "verify/updatetemplate", Method::Get, "templateId sourceType sendMethod name", "fallBackMethod primaryLineNumber secondaryLineNumber switchTTL sourceUrl sourceName textMessage voiceMessage apiKey localId"},
    Route{Endpoint::GetTemplate, "verify/gettemplate", Method::Get, "id", "apiKey localId"},
    Route{Endpoint::DeleteTemplate, "verify/deletetemplate", Method::Get, "id", "apiKey localId"},
    Route{Endpoint::MakeTts, "call/maketts", Method::Post, "receptor message", "date localid repeat tag"},
    Route{Endpoint::AccountInfo, "account/info", Method::Get, "", ""},
    Route{Endpoint::AccountConfig, "account/config", Method::Get, "", "apilogs debugmode defaultsender mincreditalarm resendfailed"},
    Route{Endpoint::MediaList, "media/list", Method::Get, "", "page size"},
    Route{Endpoint::MediaGet, "media/get", Method::Get, "id", ""},
    Route{Endpoint::MediaDelete, "media/delete", Method::Delete, "id", ""},
    Route{Endpoint::GetDate, "utils/getdate", Method::Get, "", ""}
};

[[nodiscard]] auto includesWord(std::string_view words, std::string_view name) -> bool
{
    while (!words.empty()) {
        const auto end = words.find(' ');
        if (words.substr(0, end) == name) {
            return true;
        }
        if (end == std::string_view::npos) {
            break;
        }
        words.remove_prefix(end + 1);
    }
    return false;
}

[[nodiscard]] auto parameter(const Parameters& parameters, std::string_view name)
    -> const std::string*
{
    const auto it = std::ranges::find_if(parameters, [&](const auto& field) {
        return field.first == name;
    });
    return it == parameters.end() ? nullptr : &it->second;
}

[[nodiscard]] auto hasParameter(const Parameters& parameters, std::string_view name) -> bool
{
    const auto* value = parameter(parameters, name);
    return value && !value->empty();
}

[[nodiscard]] auto validList(std::string_view value, std::size_t limit) -> bool
{
    return !value.empty() && value.front() != ',' && value.back() != ',' &&
        value.find(",,") == std::string_view::npos &&
        static_cast<std::size_t>(std::ranges::count(value, ',')) < limit;
}

[[nodiscard]] auto validIdList(std::string_view value, std::size_t limit) -> bool
{
    if (!validList(value, limit)) {
        return false;
    }
    while (!value.empty()) {
        const auto comma = value.find(',');
        const auto part = value.substr(0, comma);
        std::int64_t id{};
        const auto [end, error] = std::from_chars(part.data(), part.data() + part.size(), id);
        if (error != std::errc{} || end != part.data() + part.size() || id <= 0) {
            return false;
        }
        if (comma == std::string_view::npos) {
            break;
        }
        value.remove_prefix(comma + 1);
    }
    return true;
}

[[nodiscard]] auto joinIds(std::span<const std::int64_t> ids) -> std::string
{
    std::string joined;
    for (const auto id : ids) {
        if (!joined.empty()) {
            joined += ',';
        }
        joined += std::to_string(id);
    }
    return joined;
}

[[nodiscard]] auto jsonQuote(std::string_view value) -> std::string
{
    constexpr std::string_view hex{"0123456789abcdef"};
    std::string result{"\""};
    for (const auto c : value) {
        const auto byte = static_cast<unsigned char>(c);
        if (c == '"' || c == '\\') {
            result += '\\';
            result += c;
        } else if (byte < 0x20) {
            result += "\\u00";
            result += hex[byte >> 4];
            result += hex[byte & 15];
        } else {
            result += c;
        }
    }
    result += '"';
    return result;
}

template<class Range, class Formatter>
[[nodiscard]] auto jsonArray(const Range& values, Formatter format) -> std::string
{
    std::string result{"["};
    bool first{true};
    for (const auto& value : values) {
        if (!first) {
            result += ',';
        }
        first = false;
        result += format(value);
    }
    result += ']';
    return result;
}

void addOptional(Parameters& fields, std::string_view name,
                 const std::optional<std::string>& value)
{
    if (value) {
        fields.emplace_back(name, *value);
    }
}

template<class T>
void addNumber(Parameters& fields, std::string_view name, const std::optional<T>& value)
{
    if (value) {
        fields.emplace_back(name, std::to_string(*value));
    }
}

// Validate UTF-8 before passing text to the remote API.
[[nodiscard]] auto validUtf8(std::string_view text) noexcept -> bool
{
    for (std::size_t i{}; i < text.size();) {
        const auto first = static_cast<unsigned char>(text[i++]);
        if (first <= 0x7f) {
            continue;
        }
        std::size_t remaining{};
        unsigned char minimum{0x80};
        unsigned char maximum{0xbf};
        if (first >= 0xc2 && first <= 0xdf) {
            remaining = 1;
        } else if (first >= 0xe0 && first <= 0xef) {
            remaining = 2;
            if (first == 0xe0) {
                minimum = 0xa0;
            } else if (first == 0xed) {
                maximum = 0x9f;
            }
        } else if (first >= 0xf0 && first <= 0xf4) {
            remaining = 3;
            if (first == 0xf0) {
                minimum = 0x90;
            } else if (first == 0xf4) {
                maximum = 0x8f;
            }
        } else {
            return false;
        }
        if (remaining > text.size() - i) {
            return false;
        }
        const auto second = static_cast<unsigned char>(text[i++]);
        if (second < minimum || second > maximum) {
            return false;
        }
        for (std::size_t j{1}; j < remaining; ++j) {
            const auto continuation = static_cast<unsigned char>(text[i++]);
            if (continuation < 0x80 || continuation > 0xbf) {
                return false;
            }
        }
    }
    return true;
}

[[nodiscard]] auto parseJson(const std::string& body) -> std::shared_ptr<void>
{
    if (body.empty() || body.size() > maxBodySize || body.find('\0') != std::string::npos) {
        return {};
    }
    boost::system::error_code error;
    boost::json::parse_options options;
    options.max_depth = 64;
    auto parsed = boost::json::parse(body, error, {}, options);
    if (error) {
        return {};
    }
    return std::make_shared<boost::json::value>(std::move(parsed));
}

[[nodiscard]] auto validBatch(const Parameters& fields) -> bool
{
    std::size_t count{};
    for (const auto name : {"receptor", "sender", "message"}) {
        const auto* value = parameter(fields, name);
        if (!value) {
            return false;
        }
        const auto parsed = parseJson(*value);
        const auto* node = static_cast<const boost::json::value*>(parsed.get());
        const auto* array = node ? node->if_array() : nullptr;
        if (!array || array->empty() || array->size() > 200 ||
            (count != 0 && array->size() != count)) {
            return false;
        }
        count = array->size();
        for (const auto& item : *array) {
            const auto* text = item.if_string();
            if (!text || text->empty() || (std::string_view{name} == "receptor" &&
                std::string_view{text->data(), text->size()}.find(',') != std::string_view::npos)) {
                return false;
            }
        }
    }
    for (const auto name : {"type", "localmessageids"}) {
        const auto* value = parameter(fields, name);
        if (!value) {
            continue;
        }
        const auto parsed = parseJson(*value);
        const auto* node = static_cast<const boost::json::value*>(parsed.get());
        const auto* array = node ? node->if_array() : nullptr;
        if (!array || array->size() != count) {
            return false;
        }
        for (const auto& item : *array) {
            const auto* integer = item.if_int64();
            if (!integer || (std::string_view{name} == "localmessageids" && *integer <= 0)) {
                return false;
            }
        }
    }
    return true;
}

[[nodiscard]] auto positiveInteger(std::string_view text, std::int64_t maximum) -> bool
{
    std::int64_t value{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    return error == std::errc{} && end == text.data() + text.size() &&
           value > 0 && value <= maximum;
}

[[nodiscard]] auto stringField(const JsonValue& object, std::string_view name)
    -> std::optional<std::string>
{
    const auto value = object.get(name);
    return value ? value->asString() : std::nullopt;
}

[[nodiscard]] auto integerField(const JsonValue& object, std::string_view name)
    -> std::optional<std::int64_t>
{
    const auto value = object.get(name);
    return value ? value->asInteger() : std::nullopt;
}

}

JsonValue::JsonValue(std::shared_ptr<void> value) : m_value{std::move(value)}
{
}

auto JsonValue::type() const noexcept -> JsonType
{
    const auto* value = static_cast<const boost::json::value*>(m_value.get());
    if (!value || value->is_null()) {
        return JsonType::Null;
    }
    switch (value->kind()) {
    case boost::json::kind::null: return JsonType::Null;
    case boost::json::kind::bool_: return JsonType::Boolean;
    case boost::json::kind::int64:
    case boost::json::kind::uint64: return JsonType::Integer;
    case boost::json::kind::double_: return JsonType::Number;
    case boost::json::kind::string: return JsonType::String;
    case boost::json::kind::array: return JsonType::Array;
    case boost::json::kind::object: return JsonType::Object;
    }
    return JsonType::Null;
}

auto JsonValue::get(std::string_view key) const -> std::optional<JsonValue>
{
    auto* value = static_cast<boost::json::value*>(m_value.get());
    auto* object = value ? value->if_object() : nullptr;
    if (!object) {
        return std::nullopt;
    }
    auto* child = object->if_contains(boost::json::string_view{key.data(), key.size()});
    if (!child) {
        return std::nullopt;
    }
    return JsonValue{std::shared_ptr<void>{m_value, child}};
}

auto JsonValue::at(std::size_t index) const -> std::optional<JsonValue>
{
    auto* value = static_cast<boost::json::value*>(m_value.get());
    auto* array = value ? value->if_array() : nullptr;
    if (!array || index >= array->size()) {
        return std::nullopt;
    }
    return JsonValue{std::shared_ptr<void>{m_value, &(*array)[index]}};
}

auto JsonValue::size() const noexcept -> std::size_t
{
    const auto* value = static_cast<const boost::json::value*>(m_value.get());
    if (!value) {
        return 0;
    }
    if (const auto* array = value->if_array()) {
        return array->size();
    }
    if (const auto* object = value->if_object()) {
        return object->size();
    }
    return 0;
}

auto JsonValue::asString() const -> std::optional<std::string>
{
    const auto* value = static_cast<const boost::json::value*>(m_value.get());
    const auto* text = value ? value->if_string() : nullptr;
    if (!text) {
        return std::nullopt;
    }
    return std::string{text->data(), text->size()};
}

auto JsonValue::asInteger() const noexcept -> std::optional<std::int64_t>
{
    const auto* value = static_cast<const boost::json::value*>(m_value.get());
    if (!value) {
        return std::nullopt;
    }
    if (const auto* integer = value->if_int64()) {
        return *integer;
    }
    if (const auto* integer = value->if_uint64(); integer && *integer <=
        static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
        return static_cast<std::int64_t>(*integer);
    }
    return std::nullopt;
}

auto JsonValue::asNumber() const noexcept -> std::optional<double>
{
    const auto* value = static_cast<const boost::json::value*>(m_value.get());
    const auto* number = value ? value->if_double() : nullptr;
    return number && std::isfinite(*number) ? std::optional{*number} : std::nullopt;
}

auto JsonValue::asBoolean() const noexcept -> std::optional<bool>
{
    const auto* value = static_cast<const boost::json::value*>(m_value.get());
    const auto* boolean = value ? value->if_bool() : nullptr;
    return boolean ? std::optional{*boolean} : std::nullopt;
}

Client::Client(std::string apiKey, Transport transport)
    : m_apiKey{std::move(apiKey)},
      m_transport{transport ? std::move(transport) : Transport{curlTransport}}
{
}

auto Client::finish(Result result) const -> Result
{
    if (!result) {
        return result;
    }
    auto& response = *result;
    const JsonValue root{parseJson(response.body)};
    const auto envelope = root.get("return");
    const auto status = envelope ? integerField(*envelope, "status") : std::nullopt;
    const auto message = envelope ? stringField(*envelope, "message") : std::nullopt;
    const auto apiStatus = status && *status >= 0 && *status <= std::numeric_limits<int>::max()
        ? std::optional{static_cast<int>(*status)} : std::nullopt;
    if (response.status != 200) {
        return std::unexpected(Error{ErrorKind::Http, response.status,
            message.value_or("Kavenegar returned a non-200 HTTP status"),
            std::move(response.body), apiStatus});
    }
    if (!apiStatus || !message) {
        return std::unexpected(protocol("Malformed Kavenegar response envelope", response.status,
                                        std::move(response.body)));
    }
    if (*apiStatus != 200) {
        return std::unexpected(Error{ErrorKind::Api, *apiStatus, *message,
                                     std::move(response.body), apiStatus});
    }
    response.apiStatus = *apiStatus;
    response.message = *message;
    response.entries = root.get("entries").value_or(JsonValue{});
    response.metadata = root.get("metadata").value_or(JsonValue{});
    return result;
}

auto Client::call(std::string_view path, Method method, const Parameters& parameters,
                  std::optional<Upload> upload, bool multipart) const -> Result
{
    if (!validKey(m_apiKey)) {
        return invalid("Invalid API key format");
    }
    Request request;
    request.method = method;
    request.url = "https://api.kavenegar.com/v1/" + m_apiKey + "/" +
                  std::string{path} + ".json";
    request.upload = std::move(upload);
    request.multipart = multipart;
    std::size_t inputSize{};
    for (const auto& [key, value] : parameters) {
        if (key.size() > maxFormSize - inputSize ||
            value.size() > maxFormSize - inputSize - key.size()) {
            return invalid("Request parameters exceed the SDK size limit");
        }
        inputSize += key.size() + value.size();
        if (!validUtf8(value)) {
            return invalid("Request parameter is not valid UTF-8");
        }
        if (multipart) {
            request.multipartFields.emplace_back(key, value);
            continue;
        }
        if (!request.form.empty()) {
            request.form += '&';
        }
        request.form += encode(key) + '=' + encode(value);
        if (request.form.size() > maxFormSize) {
            return invalid("Encoded request exceeds the SDK size limit");
        }
    }
    if (method != Method::Post && !request.form.empty()) {
        request.url += '?' + request.form;
        request.form.clear();
    }
    return finish(m_transport(request));
}

auto Client::invoke(Endpoint endpoint, const Parameters& parameters) const -> Result
{
    const auto route = std::ranges::find(routes, endpoint, &Route::endpoint);
    if (route == routes.end()) {
        return invalid("Unsupported REST endpoint");
    }
    for (std::size_t i{}; i < parameters.size(); ++i) {
        const auto& name = parameters[i].first;
        if ((!includesWord(route->required, name) && !includesWord(route->optional, name)) ||
            std::ranges::any_of(std::span{parameters}.first(i), [&](const auto& field) {
                return field.first == name;
            })) {
            return invalid("Unknown or duplicate REST parameter");
        }
    }
    auto required = route->required;
    while (!required.empty()) {
        const auto end = required.find(' ');
        if (!hasParameter(parameters, required.substr(0, end))) {
            return invalid("Required REST parameter missing");
        }
        if (end == std::string_view::npos) {
            break;
        }
        required.remove_prefix(end + 1);
    }
    if (endpoint == Endpoint::CloneTemplate &&
        !hasParameter(parameters, "sourceTemplateId") &&
        !hasParameter(parameters, "sourceTemplateName")) {
        return invalid("A source template ID or name is required");
    }
    if (endpoint == Endpoint::Send || endpoint == Endpoint::MakeTts) {
        if (!validList(*parameter(parameters, "receptor"), 200)) {
            return invalid("Send requires 1–200 recipients");
        }
    }
    if (endpoint == Endpoint::SendArray && !validBatch(parameters)) {
        return invalid("Invalid SMS batch or mismatched parallel arrays");
    }
    if ((endpoint == Endpoint::Send || endpoint == Endpoint::MakeTts) &&
        hasParameter(parameters, "localid")) {
        const auto& ids = *parameter(parameters, "localid");
        const auto& recipients = *parameter(parameters, "receptor");
        if (!validIdList(ids, 200) ||
            std::ranges::count(ids, ',') != std::ranges::count(recipients, ',')) {
            return invalid("Local IDs must match recipients");
        }
    }
    if (const auto* read = parameter(parameters, "isread");
        read && *read != "0" && *read != "1") {
        return invalid("isread must be zero or one");
    }
    if (endpoint == Endpoint::LatestOutbox) {
        if (const auto* size = parameter(parameters, "pagesize");
            size && !positiveInteger(*size, 500)) {
            return invalid("pagesize must be between 1 and 500");
        }
    }
    for (const auto name : {"page", "pagenumber", "size"}) {
        if (const auto* value = parameter(parameters, name);
            value && !positiveInteger(*value, std::numeric_limits<int>::max())) {
            return invalid("Page number and page size must be positive integers");
        }
    }
    if (endpoint == Endpoint::Status || endpoint == Endpoint::Select || endpoint == Endpoint::Cancel) {
        if (!validIdList(*parameter(parameters, "messageid"), 500)) {
            return invalid("Request requires 1–500 positive message IDs");
        }
    }
    if (endpoint == Endpoint::StatusByLocalId &&
        !validIdList(*parameter(parameters, "localid"), 500)) {
        return invalid("Request requires 1–500 positive local IDs");
    }
    const auto method = endpoint == Endpoint::AccountConfig && !parameters.empty()
        ? Method::Post : route->method;
    return call(route->path, method, parameters, {}, route->multipart);
}

auto Client::send(std::string_view receptor, std::string_view message,
                  const SendOptions& options, Method method) const -> Result
{
    if (!validList(receptor, 200) || message.empty() ||
        (method != Method::Post && method != Method::Get)) {
        return invalid("SMS requires a message, 1–200 recipients and GET or POST");
    }
    if (options.localId && (!validIdList(*options.localId, 200) ||
        std::ranges::count(*options.localId, ',') != std::ranges::count(receptor, ','))) {
        return invalid("Local IDs must match recipients");
    }
    Parameters fields{{"receptor", std::string{receptor}}, {"message", std::string{message}}};
    addOptional(fields, "sender", options.sender);
    addNumber(fields, "date", options.date);
    addOptional(fields, "localid", options.localId);
    addOptional(fields, "tag", options.tag);
    addOptional(fields, "policy", options.policy);
    addNumber(fields, "type", options.type);
    addNumber(fields, "hide", options.hide);
    addOptional(fields, "mediaid", options.mediaId);
    return call("sms/send", method, fields);
}

auto Client::sendArray(std::span<const Sms> messages, const BatchOptions& options) const -> Result
{
    if (messages.empty() || messages.size() > 200 ||
        std::ranges::any_of(messages, [](const auto& sms) {
            return sms.receptor.empty() || sms.sender.empty() || sms.message.empty() ||
                   sms.receptor.find(',') != std::string::npos;
        }) || (!options.types.empty() && options.types.size() != messages.size()) ||
        (!options.localMessageIds.empty() && options.localMessageIds.size() != messages.size()) ||
        std::ranges::any_of(options.localMessageIds, [](auto id) { return id <= 0; })) {
        return invalid("Invalid SMS batch or mismatched parallel arrays");
    }
    Parameters fields{
        {"receptor", jsonArray(messages, [](const auto& sms) { return jsonQuote(sms.receptor); })},
        {"sender", jsonArray(messages, [](const auto& sms) { return jsonQuote(sms.sender); })},
        {"message", jsonArray(messages, [](const auto& sms) { return jsonQuote(sms.message); })}};
    addNumber(fields, "date", options.date);
    if (!options.types.empty()) {
        fields.emplace_back("type", jsonArray(options.types, [](auto type) { return std::to_string(type); }));
    }
    if (!options.localMessageIds.empty()) {
        fields.emplace_back("localmessageids", jsonArray(options.localMessageIds,
            [](auto id) { return std::to_string(id); }));
    }
    addNumber(fields, "hide", options.hide);
    addOptional(fields, "tag", options.tag);
    addOptional(fields, "policy", options.policy);
    addOptional(fields, "mediaid", options.mediaId);
    return invoke(Endpoint::SendArray, fields);
}

auto Client::verify(std::string_view receptor, std::string_view token,
                    std::string_view templateName, const VerifyOptions& options) const -> Result
{
    Parameters fields{{"receptor", std::string{receptor}}, {"token", std::string{token}},
                      {"template", std::string{templateName}}};
    addOptional(fields, "token2", options.token2);
    addOptional(fields, "token3", options.token3);
    addOptional(fields, "token10", options.token10);
    addOptional(fields, "token20", options.token20);
    addOptional(fields, "type", options.type);
    addOptional(fields, "tag", options.tag);
    return invoke(Endpoint::VerifyLookup, fields);
}

auto Client::status(std::span<const std::int64_t> ids) const -> Result
{
    return ids.size() <= 500 ? invoke(Endpoint::Status, {{"messageid", joinIds(ids)}})
                            : invalid("Too many message IDs");
}

auto Client::statusByLocalId(std::span<const std::int64_t> ids) const -> Result
{
    return ids.size() <= 500 ? invoke(Endpoint::StatusByLocalId, {{"localid", joinIds(ids)}})
                            : invalid("Too many local IDs");
}

auto Client::select(std::span<const std::int64_t> ids) const -> Result
{
    return ids.size() <= 500 ? invoke(Endpoint::Select, {{"messageid", joinIds(ids)}})
                            : invalid("Too many message IDs");
}

auto Client::cancel(std::span<const std::int64_t> ids) const -> Result
{
    return ids.size() <= 500 ? invoke(Endpoint::Cancel, {{"messageid", joinIds(ids)}})
                            : invalid("Too many message IDs");
}

auto Client::accountInfo() const -> Result
{
    return invoke(Endpoint::AccountInfo);
}

auto Client::statusByReceptor(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::StatusByReceptor, parameters);
}

auto Client::selectOutbox(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::SelectOutbox, parameters);
}

auto Client::latestOutbox(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::LatestOutbox, parameters);
}

auto Client::countOutbox(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::CountOutbox, parameters);
}

auto Client::receive(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::Receive, parameters);
}

auto Client::inboxPaged(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::InboxPaged, parameters);
}

auto Client::blockedList(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::BlockedList, parameters);
}

auto Client::blockedAdd(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::BlockedAdd, parameters);
}

auto Client::blockedRemove(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::BlockedRemove, parameters);
}

auto Client::blockedExists(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::BlockedExists, parameters);
}

auto Client::countInbox(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::CountInbox, parameters);
}

auto Client::templateList(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::TemplateList, parameters);
}

auto Client::cloneTemplate(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::CloneTemplate, parameters);
}

auto Client::addTemplate(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::AddTemplate, parameters);
}

auto Client::updateTemplate(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::UpdateTemplate, parameters);
}

auto Client::getTemplate(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::GetTemplate, parameters);
}

auto Client::deleteTemplate(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::DeleteTemplate, parameters);
}

auto Client::makeTts(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::MakeTts, parameters);
}

auto Client::accountConfig(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::AccountConfig, parameters);
}

auto Client::mediaList(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::MediaList, parameters);
}

auto Client::mediaGet(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::MediaGet, parameters);
}

auto Client::mediaDelete(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::MediaDelete, parameters);
}

auto Client::getDate(const Parameters& parameters) const -> Result
{
    return invoke(Endpoint::GetDate, parameters);
}

auto Client::uploadMedia(Upload upload) const -> Result
{
    const bool image = upload.mimeType == "image/jpeg" || upload.mimeType == "image/gif";
    const bool video = upload.mimeType == "video/mp4";
    const auto limit = static_cast<std::size_t>(image ? 10 : 20) * 1024 * 1024;
    auto filename = upload.filename;
    std::ranges::transform(filename, filename.begin(), [](char c) {
        return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
    });
    const bool extensionMatches =
        (upload.mimeType == "image/jpeg" && (filename.ends_with(".jpg") || filename.ends_with(".jpeg"))) ||
        (upload.mimeType == "image/gif" && filename.ends_with(".gif")) ||
        (video && filename.ends_with(".mp4"));
    if ((!image && !video) || !extensionMatches || upload.bytes.empty() || upload.bytes.size() > limit ||
        upload.filename.empty() || upload.filename.find_first_of("/\\\r\n") != std::string::npos ||
        upload.filename.find('\0') != std::string::npos) {
        return invalid("Unsupported media type, filename or size");
    }
    return call("media/upload", Method::Post, {}, std::move(upload), true);
}

auto decodeMessages(const Response& response) -> std::expected<std::vector<Message>, Error>
{
    if (response.entries.type() != JsonType::Array) {
        return std::unexpected(protocol("Expected a message array"));
    }
    std::vector<Message> result;
    result.reserve(response.entries.size());
    for (std::size_t i{}; i < response.entries.size(); ++i) {
        const auto entry = response.entries.at(i);
        const auto id = entry ? integerField(*entry, "messageid") : std::nullopt;
        if (!id || *id <= 0) {
            return std::unexpected(protocol("Invalid message ID in response"));
        }
        for (const auto name : {"message", "statustext", "sender", "receptor"}) {
            if (const auto field = entry->get(name);
                field && field->type() != JsonType::Null && !field->asString()) {
                return std::unexpected(protocol("Invalid message string field"));
            }
        }
        for (const auto name : {"status", "date", "cost"}) {
            if (const auto field = entry->get(name);
                field && field->type() != JsonType::Null && !field->asInteger()) {
                return std::unexpected(protocol("Invalid message integer field"));
            }
        }
        result.push_back(Message{*id, stringField(*entry, "message"),
            integerField(*entry, "status"), stringField(*entry, "statustext"),
            stringField(*entry, "sender"), stringField(*entry, "receptor"),
            integerField(*entry, "date"), integerField(*entry, "cost")});
    }
    return result;
}

auto decodeAccount(const Response& response) -> std::expected<Account, Error>
{
    const auto credit = integerField(response.entries, "remaincredit");
    const auto expiry = integerField(response.entries, "expiredate");
    const auto type = stringField(response.entries, "type");
    if (!credit || !expiry || !type) {
        return std::unexpected(protocol("Invalid account information response"));
    }
    return Account{*credit, *expiry, *type};
}

}
