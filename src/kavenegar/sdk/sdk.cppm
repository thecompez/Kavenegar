module;

#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

export module kavenegar.sdk;

export import kavenegar.model;
export import kavenegar.transport;

export namespace kavenegar::sdk {

/** JSON namespace exposed for consumers of the SDK. */
namespace json = kavenegar::json;

using model::ErrorKind;
using model::Error;
using model::JsonValue;
using model::JsonType;
using model::Response;
using model::Upload;
using model::Result;
using model::Parameters;
using model::Endpoint;
using model::SendOptions;
using model::Sms;
using model::BatchOptions;
using model::VerifyOptions;
using model::Message;
using model::Account;
using transport::Method;
using transport::Request;
using transport::HttpResponse;
using transport::TransportResult;
using transport::Transport;

/** Decodes message records without guessing missing fields or coercing strings. */
[[nodiscard]] auto decodeMessages(const Response& response)
    -> std::expected<std::vector<Message>, Error>;

/** Decodes an account/info response. */
[[nodiscard]] auto decodeAccount(const Response& response) -> std::expected<Account, Error>;

/** Synchronous API client. Credentials and transport are owned; no shared request state. */
class Client final {
public:
    /** Constructs a client; invalid keys fail before any request. */
    explicit Client(std::string apiKey, Transport exchange = {});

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
    [[nodiscard]] auto execute(Endpoint endpoint, const Parameters& parameters,
                               std::optional<Method> method = {}) const -> Result;

    std::string m_apiKey;
    Transport m_transport;
};

}
