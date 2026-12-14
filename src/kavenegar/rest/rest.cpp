module;

#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <meta>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>

module kavenegar.rest;

import kavenegar.json;
import kavenegar.model;
import kavenegar.transport;

namespace kavenegar::rest {

using model::Error;
using model::ErrorKind;
using model::Endpoint;
using model::Parameters;
using model::JsonType;
using model::Upload;
using transport::Method;
using transport::Request;

namespace {

constexpr std::size_t maxFormSize{8 * 1024 * 1024};

[[nodiscard]] auto invalid(std::string message) -> std::unexpected<Error>
{
    return std::unexpected(Error{ErrorKind::InvalidInput, 0, std::move(message), {}, {}});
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

/** Every declared endpoint has exactly one route. Upload is a separate binary contract. */
consteval auto completeRouteTable() -> bool
{
    template for (constexpr auto enumerator :
        std::define_static_array(std::meta::enumerators_of(^^Endpoint))) {
        if (std::ranges::count(routes, [:enumerator:], &Route::endpoint) != 1) {
            return false;
        }
    }
    return true;
}

static_assert(completeRouteTable(), "REST endpoint metadata must be complete and unique");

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
[[nodiscard]] auto validBatch(const Parameters& fields) -> bool
{
    std::size_t count{};
    for (const auto name : {"receptor", "sender", "message"}) {
        const auto* value = parameter(fields, name);
        if (!value) {
            return false;
        }
        const auto array = json::parse(*value);
        if (!array || array->type() != JsonType::Array || array->size() == 0 || array->size() > 200 ||
            (count != 0 && array->size() != count)) {
            return false;
        }
        count = array->size();
        for (std::size_t i{}; i < array->size(); ++i) {
            const auto item = array->at(i);
            const auto text = item ? item->asString() : std::nullopt;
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
        const auto array = json::parse(*value);
        if (!array || array->type() != JsonType::Array || array->size() != count) {
            return false;
        }
        for (std::size_t i{}; i < array->size(); ++i) {
            const auto item = array->at(i);
            const auto integer = item ? item->asInteger() : std::nullopt;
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

[[nodiscard]] auto makeRequest(std::string_view path, Method method,
                               const Parameters& parameters, std::string_view apiKey,
                               std::optional<Upload> upload = {}, bool multipart = false) -> Prepared
{
    if (!validKey(apiKey)) {
        return invalid("Invalid API key format");
    }
    Request request;
    request.method = method;
    request.url = "https://api.kavenegar.com/v1/" + std::string{apiKey} + "/" +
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
        if (!json::validUtf8(value)) {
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
    return request;
}

}

auto prepare(Endpoint endpoint, const Parameters& parameters, std::string_view apiKey,
             std::optional<Method> overrideMethod) -> Prepared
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
    if (endpoint == Endpoint::Send || endpoint == Endpoint::MakeTts) {
        if (const auto* ids = parameter(parameters, "localid")) {
            const auto& recipients = *parameter(parameters, "receptor");
            if (!validIdList(*ids, 200) ||
                std::ranges::count(*ids, ',') != std::ranges::count(recipients, ',')) {
                return invalid("Local IDs must match recipients");
            }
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
    if (overrideMethod && (endpoint != Endpoint::Send ||
        (*overrideMethod != Method::Get && *overrideMethod != Method::Post))) {
        return invalid("Unsupported method override");
    }
    const auto method = overrideMethod.value_or(
        endpoint == Endpoint::AccountConfig && !parameters.empty() ? Method::Post : route->method);
    return makeRequest(route->path, method, parameters, apiKey, {}, route->multipart);
}

auto prepareUpload(Upload upload, std::string_view apiKey) -> Prepared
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
    return makeRequest("media/upload", Method::Post, {}, apiKey, std::move(upload), true);
}

}
