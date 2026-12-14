module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <utility>
#include <vector>

export module kavenegar.model;

export import kavenegar.json;

export namespace kavenegar::model {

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
using JsonValue = kavenegar::json::Value;

/** JSON type discriminator. */
using JsonType = kavenegar::json::Type;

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

/** Recoverable SDK result. */
using Result = std::expected<Response, Error>;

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

}
