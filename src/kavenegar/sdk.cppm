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

export module kavenegar.sdk;

namespace kavenegar::sdk::json {

struct Node;

}

export namespace kavenegar::sdk::json {

/** JSON types without implicit conversion between integer and floating-point values. */
enum class Type {
    Null,
    Boolean,
    Integer,
    Number,
    String,
    Array,
    Object
};

/** Immutable JSON value. Child views retain ownership of the complete parsed tree. */
class Value final {
public:
    /** Constructs JSON null. */
    Value() = default;

    /** Returns the actual JSON type. */
    [[nodiscard]] auto type() const noexcept -> Type;

    /** Returns a member, or no value for an absent key or incompatible type. */
    [[nodiscard]] auto get(std::string_view key) const -> std::optional<Value>;

    /** Returns an array element, or no value for an invalid index or type. */
    [[nodiscard]] auto at(std::size_t index) const -> std::optional<Value>;

    /** Returns the number of members or elements, or zero for a scalar. */
    [[nodiscard]] auto size() const noexcept -> std::size_t;

    /** Returns an owned string without coercion. */
    [[nodiscard]] auto asString() const -> std::optional<std::string>;

    /** Returns a signed 64-bit integer if representable. */
    [[nodiscard]] auto asInteger() const noexcept -> std::optional<std::int64_t>;

    /** Returns a finite floating-point value, without integer coercion. */
    [[nodiscard]] auto asNumber() const noexcept -> std::optional<double>;

    /** Returns a boolean without coercion. */
    [[nodiscard]] auto asBoolean() const noexcept -> std::optional<bool>;

private:
    explicit Value(std::shared_ptr<const Node> node);

    std::shared_ptr<const Node> m_node;

    friend auto parse(std::string_view text) -> std::optional<Value>;
};

/** Parses bounded RFC 8259 JSON; rejects malformed UTF-8, duplicate keys and
 *  unrepresentable numbers. Allocation failures propagate as exceptions.
 */
[[nodiscard]] auto parse(std::string_view text) -> std::optional<Value>;

/** Validates UTF-8, including scalar range, shortest form and surrogate exclusions. */
[[nodiscard]] auto validUtf8(std::string_view text) noexcept -> bool;

/** Encodes a JSON string literal. Returns no value for invalid UTF-8. */
[[nodiscard]] auto quote(std::string_view text) -> std::optional<std::string>;

}

export namespace kavenegar::sdk {

/** HTTP methods supported by the REST API. */
enum class Method {
    Get,
    Post,
    Delete
};

/** Recoverable failure category at the SDK boundary. */
enum class ErrorKind {
    InvalidInput,
    Transport,
    Http,
    Protocol,
    Api
};

/** Failure details. A response body or server message may contain private data. */
struct Error {
    ErrorKind kind{};
    long code{};
    std::string message;
    std::string responseBody;
    std::optional<int> apiStatus;
};

/** JSON value type used for REST entries and metadata. */
using JsonValue = json::Value;

/** JSON type discriminator. */
using JsonType = json::Type;

/** Validated successful API envelope, with the original response body for diagnostics.
 * The entries and metadata can be objects, arrays, or null.
 */
struct Response {
    long status{};
    std::string body;
    int apiStatus{};
    std::string message;
    JsonValue entries;
    JsonValue metadata;
};

/** Media data owned by a synchronous request. */
struct Upload {
    std::string filename;
    std::string mimeType;
    std::vector<std::byte> bytes;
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

/** Recoverable SDK result. */
using Result = std::expected<Response, Error>;

/** Injectable synchronous transport. It must not retain the request reference. */
using Transport = std::function<Result(const Request&)>;

/** Owned, unencoded wire parameters. Names are validated against the endpoint. */
using Parameters = std::vector<std::pair<std::string, std::string>>;

/** Documented REST routes, not arbitrary URLs. */
enum class Endpoint {
    Send,
    SendArray,
    Status,
    StatusByLocalId,
    StatusByReceptor,
    Select,
    SelectOutbox,
    LatestOutbox,
    CountOutbox,
    Cancel,
    Receive,
    InboxPaged,
    BlockedList,
    BlockedAdd,
    BlockedRemove,
    BlockedExists,
    CountInbox,
    VerifyLookup,
    TemplateList,
    CloneTemplate,
    AddTemplate,
    UpdateTemplate,
    GetTemplate,
    DeleteTemplate,
    MakeTts,
    AccountInfo,
    AccountConfig,
    MediaList,
    MediaGet,
    MediaDelete,
    GetDate
};

/** Optional simple SMS parameters, encoded as UTF-8. */
struct SendOptions {
    std::optional<std::string> sender;
    std::optional<std::int64_t> date;
    std::optional<std::string> localId;
    std::optional<std::string> tag;
    std::optional<std::string> policy;
    std::optional<int> type;
    std::optional<bool> hide;
    std::optional<std::string> mediaId;
};

/** One SMS in a group send. */
struct Sms {
    std::string receptor;
    std::string sender;
    std::string message;
};

/** Optional group send parameters. Parallel arrays must match the message count. */
struct BatchOptions {
    std::optional<std::int64_t> date;
    std::vector<int> types;
    std::vector<std::int64_t> localMessageIds;
    std::optional<bool> hide;
    std::optional<std::string> tag;
    std::optional<std::string> policy;
    std::optional<std::string> mediaId;
};

/** Verification template parameters. */
struct VerifyOptions {
    std::optional<std::string> token2;
    std::optional<std::string> token3;
    std::optional<std::string> token10;
    std::optional<std::string> token20;
    std::optional<std::string> type;
    std::optional<std::string> tag;
};

/** Common message record; fields absent from status-only or inbound records are optional. */
struct Message {
    std::int64_t messageId{};
    std::optional<std::string> text;
    std::optional<std::int64_t> status;
    std::optional<std::string> statusText;
    std::optional<std::string> sender;
    std::optional<std::string> receptor;
    std::optional<std::int64_t> date;
    std::optional<std::int64_t> cost;
};

/** Account information with credit in Iranian rials and Unix expiry time. */
struct Account {
    std::int64_t remainingCredit{};
    std::int64_t expiryDate{};
    std::string type;
};

/** Decodes message records without guessing missing fields or coercing strings. */
[[nodiscard]] auto decodeMessages(const Response& response)
    -> std::expected<std::vector<Message>, Error>;

/** Decodes an account/info response. */
[[nodiscard]] auto decodeAccount(const Response& response) -> std::expected<Account, Error>;

/** Synchronous API client. Credentials and transport are owned; no shared request state. */
class Client final {
public:
    /** Constructs a client; invalid keys fail before any request. */
    explicit Client(std::string apiKey, Transport transport = {});

    /** Invokes a documented route with unencoded named parameters. */
    [[nodiscard]] auto invoke(Endpoint endpoint, const Parameters& parameters = {}) const -> Result;

    /** Sends a message to 1–200 comma-separated recipients; POST is preferred. */
    [[nodiscard]] auto send(std::string_view receptor, std::string_view message,
                            const SendOptions& options = {}, Method method = Method::Post) const
        -> Result;
    /** Sends up to 200 different messages via JSON arrays in form fields. */
    [[nodiscard]] auto sendArray(std::span<const Sms> messages,
                                 const BatchOptions& options = {}) const -> Result;
    /** Sends an OTP using an existing verification template. */
    [[nodiscard]] auto verify(std::string_view receptor, std::string_view token,
                              std::string_view templateName,
                              const VerifyOptions& options = {}) const -> Result;
    /** Retrieves delivery status for 1–500 positive message IDs. */
    [[nodiscard]] auto status(std::span<const std::int64_t> ids) const -> Result;
    /** Retrieves status using local IDs; uses the documented conservative 500 limit. */
    [[nodiscard]] auto statusByLocalId(std::span<const std::int64_t> ids) const -> Result;
    /** Retrieves message details for 1–500 positive message IDs. */
    [[nodiscard]] auto select(std::span<const std::int64_t> ids) const -> Result;
    /** Cancels scheduled messages for 1–500 positive IDs. */
    [[nodiscard]] auto cancel(std::span<const std::int64_t> ids) const -> Result;
    /** Retrieves account information. */
    [[nodiscard]] auto accountInfo() const -> Result;
    /** Lists delivery status by recipient and date. See the REST reference for parameter names. */
    [[nodiscard]] auto statusByReceptor(const Parameters& parameters) const -> Result;
    /** Lists outgoing messages by date. See the REST reference for parameter names. */
    [[nodiscard]] auto selectOutbox(const Parameters& parameters) const -> Result;
    /** Lists the most recent outgoing messages. See the REST reference for parameter names. */
    [[nodiscard]] auto latestOutbox(const Parameters& parameters = {}) const -> Result;
    /** Counts outgoing messages. See the REST reference for parameter names. */
    [[nodiscard]] auto countOutbox(const Parameters& parameters) const -> Result;
    /** Receives messages for a line. See the REST reference for parameter names. */
    [[nodiscard]] auto receive(const Parameters& parameters) const -> Result;
    /** Receives a page of incoming messages. See the REST reference for parameter names. */
    [[nodiscard]] auto inboxPaged(const Parameters& parameters) const -> Result;
    /** Lists blocked numbers for a line. See the REST reference for parameter names. */
    [[nodiscard]] auto blockedList(const Parameters& parameters) const -> Result;
    /** Adds blocked numbers to a line. See the REST reference for parameter names. */
    [[nodiscard]] auto blockedAdd(const Parameters& parameters) const -> Result;
    /** Removes blocked numbers from a line. See the REST reference for parameter names. */
    [[nodiscard]] auto blockedRemove(const Parameters& parameters) const -> Result;
    /** Checks blocked-number membership. See the REST reference for parameter names. */
    [[nodiscard]] auto blockedExists(const Parameters& parameters) const -> Result;
    /** Counts incoming messages. See the REST reference for parameter names. */
    [[nodiscard]] auto countInbox(const Parameters& parameters) const -> Result;
    /** Lists verification templates. See the REST reference for parameter names. */
    [[nodiscard]] auto templateList(const Parameters& parameters = {}) const -> Result;
    /** Clones a verification template. See the REST reference for parameter names. */
    [[nodiscard]] auto cloneTemplate(const Parameters& parameters) const -> Result;
    /** Creates a verification template. See the REST reference for parameter names. */
    [[nodiscard]] auto addTemplate(const Parameters& parameters) const -> Result;
    /** Updates a verification template. See the REST reference for parameter names. */
    [[nodiscard]] auto updateTemplate(const Parameters& parameters) const -> Result;
    /** Gets a verification template. See the REST reference for parameter names. */
    [[nodiscard]] auto getTemplate(const Parameters& parameters) const -> Result;
    /** Deletes a verification template. See the REST reference for parameter names. */
    [[nodiscard]] auto deleteTemplate(const Parameters& parameters) const -> Result;
    /** Sends a text-to-speech call. See the REST reference for parameter names. */
    [[nodiscard]] auto makeTts(const Parameters& parameters) const -> Result;
    /** Reads or changes account configuration. See the REST reference for parameter names. */
    [[nodiscard]] auto accountConfig(const Parameters& parameters = {}) const -> Result;
    /** Lists uploaded media. See the REST reference for parameter names. */
    [[nodiscard]] auto mediaList(const Parameters& parameters = {}) const -> Result;
    /** Gets media details. See the REST reference for parameter names. */
    [[nodiscard]] auto mediaGet(const Parameters& parameters) const -> Result;
    /** Deletes an uploaded media item. See the REST reference for parameter names. */
    [[nodiscard]] auto mediaDelete(const Parameters& parameters) const -> Result;
    /** Gets the Kavenegar server date. See the REST reference for parameter names. */
    [[nodiscard]] auto getDate(const Parameters& parameters = {}) const -> Result;
    /** Uploads an image or video in a multipart File field; maximum size is checked. */
    [[nodiscard]] auto uploadMedia(Upload upload) const -> Result;

private:
    [[nodiscard]] auto call(std::string_view path, Method method, const Parameters& parameters,
                            std::optional<Upload> upload = {}, bool multipart = false) const
        -> Result;
    [[nodiscard]] auto finish(Result result) const -> Result;
    std::string m_apiKey;
    Transport m_transport;
};

}

namespace kavenegar::sdk {

[[nodiscard]] auto curlTransport(const Request& request) -> Result;

}
