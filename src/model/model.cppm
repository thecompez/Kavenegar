/*!
 * @file        model.cppm
 * @brief       This file is part of the Kavenegar C++ SDK.
 * @details     Owns domain records, service errors, request options and
 *              the annotated endpoint and wire-field contracts.
 *
 *              Reflection derives mapping and validation from these declarations;
 *              the model performs no network I/O.
 *
 * @author      <a href='https://github.com/thecompez'>Kambiz Asadzadeh</a>
 * @since       2.0.0
 * @copyright   Copyright (c) 2019 Kambiz Asadzadeh
 * @license     https://github.com/thecompez/Kavenegar/blob/main/LICENSE
 */

module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <utility>
#include <vector>

/*!
 * @module      kavenegar.model
 * @brief       Canonical named-module owner of the model API.
 */
export module kavenegar.model;

export import kavenegar.json;

export namespace kavenegar::model {

/*! Recoverable failure category at the SDK boundary. */
enum class ErrorKind {
    InvalidInput, ///< Local validation rejected the input.
    Transport,    ///< HTTPS exchange could not be completed.
    Http,         ///< HTTP status is not 200.
    Protocol,     ///< Malformed service envelope or record.
    Api           ///< Non-success Kavenegar service status.
};

/*! Failure details. A response body or server message may contain private data. */
struct Error {
    /*! @brief Recoverable failure category. */
    ErrorKind kind{};
    /*! @brief Category-specific curl, HTTP, or service status; zero for local validation. */
    long code{};
    /*! @brief Human-readable error diagnostic; may contain private data. */
    std::string message;
    /*! @brief Owned response bytes; redact before logging. */
    std::string responseBody;
    /*! @brief Service status when the envelope is available. */
    std::optional<int> apiStatus;
};

/*! JSON value type used for REST entries and metadata. */
using JsonValue = kavenegar::json::Value;

/*! JSON type discriminator. */
using JsonType = kavenegar::json::Type;

/*! Validated successful API envelope, with the original response body for diagnostics.
 * The entries and metadata can be objects, arrays, or null.
 */
struct Response {
    /*! @brief HTTP response status, 200 for validated success. */
    long status{};
    /*! @brief Owned response bytes; may contain private data. */
    std::string body;
    /*! @brief Kavenegar return.status, 200 for validated success. */
    int apiStatus{};
    /*! @brief Service return.message; may contain private data. */
    std::string message;
    /*! @brief Parsed service result, or JSON null. */
    JsonValue entries;
    /*! @brief Optional service metadata as JSON. */
    JsonValue metadata;
};

/*! Media data owned by a synchronous request. */
struct Upload {
    /*! @brief Filename for the multipart File field. */
    std::string filename;
    /*! @brief Declared JPEG, GIF or MP4 media type. */
    std::string mimeType;
    /*! @brief Owned media payload subject to size limits. */
    std::vector<std::byte> bytes;
};

/*! Recoverable SDK result. */
using Result = std::expected<Response, Error>;

/*! Owned, unencoded wire parameters. Names are validated against the endpoint. */
using Parameters = std::vector<std::pair<std::string, std::string>>;

/*! @brief HTTP methods used by the service. */
enum class Method {
    Get,   ///< Retrieve data through URL query parameters.
    Post,  ///< Submit form or multipart data.
    Delete ///< Remove data through URL query parameters.
};

namespace schema {

/*!
 * @brief       Compile-time wire-name override for a reflected model member.
 * @details     Owns its null-terminated name in structural storage.
 */
struct WireName final {
    char value[48]{}; ///< Service field name.
};

/*!
 * @brief       Compile-time REST contract attached to an endpoint enumerator.
 * @details     Required and optional names are case-sensitive, space-delimited service keys.
 *              The path excludes the API key, host, and .json suffix.
 */
struct RouteSpec final {
    char path[48]{};      ///< Relative service path.
    Method method{};      ///< Default HTTP method.
    char required[96]{};  ///< Required parameter names.
    char optional[256]{}; ///< Optional parameter names.
    bool multipart{};     ///< Whether form fields require multipart encoding.
};

}

/*! @brief Closed REST catalog; each enumerator owns exactly one route contract. */
enum class Endpoint {
    Send[[= schema::RouteSpec{
        "sms/send",
        Method::Post,
        "receptor message",
        "sender date type localid hide tag policy mediaid"}]], ///< sms/send.
    SendArray[[= schema::RouteSpec{
        "sms/sendarray",
        Method::Post,
        "receptor sender message",
        "date type localmessageids hide tag policy mediaid"}]],                ///< sms/sendarray.
    Status[[= schema::RouteSpec{"sms/status", Method::Get, "messageid", ""}]], ///< sms/status.
    StatusByLocalId[[= schema::RouteSpec{
        "sms/statuslocalmessageid",
        Method::Get,
        "localid",
        ""}]], ///< sms/statuslocalmessageid.
    StatusByReceptor[[= schema::RouteSpec{
        "sms/statusbyreceptor",
        Method::Get,
        "receptor startdate",
        "enddate"}]], ///< sms/statusbyreceptor.
    Select[[= schema::RouteSpec{"sms/select", Method::Get, "messageid", ""}]], ///< sms/select.
    SelectOutbox[[= schema::RouteSpec{
        "sms/selectoutbox",
        Method::Get,
        "startdate",
        "enddate sender"}]], ///< sms/selectoutbox.
    LatestOutbox[[= schema::RouteSpec{
        "sms/latestoutbox",
        Method::Get,
        "",
        "pagesize sender"}]], ///< sms/latestoutbox.
    CountOutbox[[= schema::RouteSpec{
        "sms/countoutbox",
        Method::Get,
        "startdate",
        "enddate status"}]], ///< sms/countoutbox.
    Cancel[[= schema::RouteSpec{"sms/cancel", Method::Post, "messageid", ""}]], ///< sms/cancel.
    Receive[[= schema::
            RouteSpec{"sms/receive", Method::Get, "linenumber isread", ""}]], ///< sms/receive.
    InboxPaged[[= schema::RouteSpec{
        "sms/inboxpaged",
        Method::Get,
        "linenumber isread",
        "startdate enddate pagenumber"}]], ///< sms/inboxpaged.
    BlockedList[[= schema::RouteSpec{
        "line/blocked/list",
        Method::Get,
        "linenumber",
        "blockreason startdate pagenumber"}]], ///< line/blocked/list.
    BlockedAdd[[= schema::RouteSpec{
        "line/blocked/add",
        Method::Post,
        "linenumber receptor",
        "",
        true}]], ///< line/blocked/add.
    BlockedRemove[[= schema::RouteSpec{
        "line/blocked/remove",
        Method::Delete,
        "linenumber receptor",
        ""}]], ///< line/blocked/remove.
    BlockedExists[[= schema::RouteSpec{
        "line/blocked/exists",
        Method::Get,
        "linenumber receptor",
        ""}]], ///< line/blocked/exists.
    CountInbox[[= schema::RouteSpec{
        "sms/countinbox",
        Method::Get,
        "startdate",
        "enddate linenumber isread"}]], ///< sms/countinbox.
    VerifyLookup[[= schema::RouteSpec{
        "verify/lookup",
        Method::Post,
        "receptor token template",
        "token2 token3 token10 token20 type tag"}]], ///< verify/lookup.
    TemplateList[[= schema::RouteSpec{
        "verify/templatelist",
        Method::Get,
        "",
        "page apiKey localId"}]], ///< verify/templatelist.
    CloneTemplate[[= schema::RouteSpec{
        "verify/clonetemplate",
        Method::Get,
        "newTemplateName",
        "sourceTemplateId sourceTemplateName apiKey localId"}]], ///< verify/clonetemplate.
    AddTemplate[[= schema::RouteSpec{
        "verify/addtemplate",
        Method::Get,
        "sourceType sendMethod name",
        "sourceUrl sourceName fallBackMethod primaryLineNumber secondaryLineNumber switchTTL textMessage voiceMessage apiKey localId"}]], ///< verify/addtemplate.
    UpdateTemplate[[= schema::RouteSpec{
        "verify/updatetemplate",
        Method::Get,
        "templateId sourceType sendMethod name",
        "fallBackMethod primaryLineNumber secondaryLineNumber switchTTL sourceUrl sourceName textMessage voiceMessage apiKey localId"}]], ///< verify/updatetemplate.
    GetTemplate[[= schema::RouteSpec{
        "verify/gettemplate",
        Method::Get,
        "id",
        "apiKey localId"}]], ///< verify/gettemplate.
    DeleteTemplate[[= schema::RouteSpec{
        "verify/deletetemplate",
        Method::Get,
        "id",
        "apiKey localId"}]], ///< verify/deletetemplate.
    MakeTts[[= schema::RouteSpec{
        "call/maketts",
        Method::Post,
        "receptor message",
        "date localid repeat tag"}]],                                        ///< call/maketts.
    AccountInfo[[= schema::RouteSpec{"account/info", Method::Get, "", ""}]], ///< account/info.
    AccountConfig[[= schema::RouteSpec{
        "account/config",
        Method::Get,
        "",
        "apilogs debugmode defaultsender mincreditalarm resendfailed"}]], ///< account/config.
    MediaList[[= schema::RouteSpec{"media/list", Method::Get, "", "page size"}]], ///< media/list.
    MediaGet[[= schema::RouteSpec{"media/get", Method::Get, "id", ""}]],          ///< media/get.
    MediaDelete[[= schema::RouteSpec{"media/delete", Method::Delete, "id", ""}]], ///< media/delete.
    GetDate[[= schema::RouteSpec{"utils/getdate", Method::Get, "", ""}]] ///< utils/getdate.
};

/*! Optional simple SMS parameters, encoded as UTF-8. */
struct SendOptions {
    /*! @brief Sender line, absent means unspecified when optional. */
    std::optional<std::string> sender;
    /*! @brief Unix timestamp in seconds, absent means unspecified. */
    std::optional<std::int64_t> date;
    /*! @brief Comma-separated positive local IDs matched to recipients. */
    [[= schema::WireName{"localid"}]] std::optional<std::string> localId;
    /*! @brief Application-defined message tag. */
    std::optional<std::string> tag;
    /*! @brief Service delivery policy. */
    std::optional<std::string> policy;
    /*! @brief Numeric service delivery type; absent omits the field. */
    std::optional<int> type;
    /*! @brief Optional message-visibility flag. */
    std::optional<bool> hide;
    /*! @brief Optional service media identifier. */
    [[= schema::WireName{"mediaid"}]] std::optional<std::string> mediaId;
};

/*! One SMS in a group send. */
struct Sms {
    /*! @brief Recipient number, represented as text. */
    std::string receptor;
    /*! @brief Required sender line for this batch item. */
    std::string sender;
    /*! @brief Nonempty UTF-8 SMS body; may contain private data. */
    std::string message;
};

/*! Optional group send parameters. Parallel arrays must match the message count. */
struct BatchOptions {
    /*! @brief Unix timestamp in seconds, absent means unspecified. */
    std::optional<std::int64_t> date;
    /*! @brief Parallel message type codes; empty omits the field. */
    [[= schema::WireName{"type"}]] std::vector<int> types;
    /*! @brief Parallel positive local IDs; empty omits the field. */
    [[= schema::WireName{"localmessageids"}]] std::vector<std::int64_t> localMessageIds;
    /*! @brief Optional message-visibility flag. */
    std::optional<bool> hide;
    /*! @brief Application-defined message tag. */
    std::optional<std::string> tag;
    /*! @brief Service delivery policy. */
    std::optional<std::string> policy;
    /*! @brief Optional service media identifier. */
    [[= schema::WireName{"mediaid"}]] std::optional<std::string> mediaId;
};

/*! Verification template parameters. */
struct VerifyOptions {
    /*! @brief Optional secondary verification token. */
    std::optional<std::string> token2;
    /*! @brief Optional third verification token. */
    std::optional<std::string> token3;
    /*! @brief Optional extended verification token 10. */
    std::optional<std::string> token10;
    /*! @brief Optional extended verification token 20. */
    std::optional<std::string> token20;
    /*! @brief Verification delivery channel, e.g. sms; absent uses service default. */
    std::optional<std::string> type;
    /*! @brief Application-defined message tag. */
    std::optional<std::string> tag;
};

/*! Common message record; fields absent from status-only or inbound records are optional. */
struct Message {
    /*! @brief Positive service-generated 64-bit ID; default zero is not a valid decoded ID. */
    [[= schema::WireName{"messageid"}]] std::int64_t messageId{};
    /*! @brief Message text when returned by the service. */
    [[= schema::WireName{"message"}]] std::optional<std::string> text;
    /*! @brief Service delivery status code, absent if not returned. */
    std::optional<std::int64_t> status;
    /*! @brief Service delivery status description. */
    [[= schema::WireName{"statustext"}]] std::optional<std::string> statusText;
    /*! @brief Sender line, absent means unspecified when optional. */
    std::optional<std::string> sender;
    /*! @brief Recipient number, represented as text. */
    std::optional<std::string> receptor;
    /*! @brief Unix timestamp in seconds, absent means unspecified. */
    std::optional<std::int64_t> date;
    /*! @brief Service-reported cost when available. */
    std::optional<std::int64_t> cost;
};

/*! Account information with credit in Iranian rials and Unix expiry time. */
struct Account {
    /*! @brief Remaining credit in Iranian rials. */
    [[= schema::WireName{"remaincredit"}]] std::int64_t remainingCredit{};
    /*! @brief Account expiry as Unix seconds. */
    [[= schema::WireName{"expiredate"}]] std::int64_t expiryDate{};
    /*! @brief Service-reported account type, such as master. */
    std::string type;
};

}
