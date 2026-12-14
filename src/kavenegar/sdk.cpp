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

module kavenegar.sdk;

namespace kavenegar::sdk {

namespace {

constexpr std::size_t maxFormSize{8 * 1024 * 1024};

[[nodiscard]] auto invalid(std::string message) -> Result
{
    return std::unexpected(Error{ErrorKind::InvalidInput, 0, std::move(message), {}, {}});
}

[[nodiscard]] auto protocol(std::string message, long status = 0, std::string body = {}) -> Error
{
    return {ErrorKind::Protocol, status, std::move(message), std::move(body), {}};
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
    const auto root = json::parse(response.body).value_or(JsonValue{});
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
                   sms.receptor.find(',') != std::string::npos ||
                   !json::validUtf8(sms.receptor) || !json::validUtf8(sms.sender) ||
                   !json::validUtf8(sms.message);
        }) || (!options.types.empty() && options.types.size() != messages.size()) ||
        (!options.localMessageIds.empty() && options.localMessageIds.size() != messages.size()) ||
        std::ranges::any_of(options.localMessageIds, [](auto id) { return id <= 0; })) {
        return invalid("Invalid SMS batch or mismatched parallel arrays");
    }
    Parameters fields{
        {"receptor", jsonArray(messages, [](const auto& sms) { return json::quote(sms.receptor).value_or(""); })},
        {"sender", jsonArray(messages, [](const auto& sms) { return json::quote(sms.sender).value_or(""); })},
        {"message", jsonArray(messages, [](const auto& sms) { return json::quote(sms.message).value_or(""); })}};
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
