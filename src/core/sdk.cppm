/*!
 * @file        sdk.cppm
 * @brief       This file is part of the Kavenegar C++ SDK.
 * @details     Owns the public synchronous REST client and its operation
 *              contracts. The client retains its credential and transport;
 *              request views are borrowed only during a call.
 *
 *              REST construction, wire decoding and HTTPS exchange remain
 *              in their respective implementation boundaries.
 *
 * @author      <a href='https://github.com/thecompez'>Kambiz Asadzadeh</a>
 * @since       2.0.0
 * @copyright   Copyright (c) 2019 Kambiz Asadzadeh
 * @license     https://github.com/thecompez/Kavenegar/blob/main/LICENSE
 */

module;

#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

/*!
 * @module      kavenegar.sdk
 * @brief       Canonical named-module owner of the client API.
 */
export module kavenegar.sdk;

export import kavenegar.model;
export import kavenegar.transport;

export namespace kavenegar::sdk {

/*! JSON namespace exposed for consumers of the SDK. */
namespace json = kavenegar::json;

/*! @brief Re-export of the model ErrorKind contract. */
using model::ErrorKind;

/*! @brief Re-export of the model Error contract. */
using model::Error;

/*! @brief Re-export of the model JsonValue contract. */
using model::JsonValue;

/*! @brief Re-export of the model JsonType contract. */
using model::JsonType;

/*! @brief Re-export of the model Response contract. */
using model::Response;

/*! @brief Re-export of the model Upload contract. */
using model::Upload;

/*! @brief Re-export of the model Result contract. */
using model::Result;

/*! @brief Re-export of the model Parameters contract. */
using model::Parameters;

/*! @brief Re-export of the model Endpoint contract. */
using model::Endpoint;

/*! @brief Re-export of the model SendOptions contract. */
using model::SendOptions;

/*! @brief Re-export of the model Sms contract. */
using model::Sms;

/*! @brief Re-export of the model BatchOptions contract. */
using model::BatchOptions;

/*! @brief Re-export of the model VerifyOptions contract. */
using model::VerifyOptions;

/*! @brief Re-export of the model Message contract. */
using model::Message;

/*! @brief Re-export of the model Account contract. */
using model::Account;

/*! @brief Re-export of the transport Method contract. */
using transport::Method;

/*! @brief Re-export of the transport Request contract. */
using transport::Request;

/*! @brief Re-export of the transport HttpResponse contract. */
using transport::HttpResponse;

/*! @brief Re-export of the transport TransportResult contract. */
using transport::TransportResult;

/*! @brief Re-export of the transport Transport contract. */
using transport::Transport;

/*!
 * @brief       Decodes message records without guessing missing fields or coercing strings.
 * @param       response Validated envelope; borrowed for the call.
 * @return      Owned records or protocol error.
 * @throws      std::bad_alloc If allocation fails.
 */
[[nodiscard]] auto decodeMessages(const Response& response)
    -> std::expected<std::vector<Message>, Error>;

/*!
 * @brief       Decodes an account/info response.
 * @param       response Validated envelope; borrowed for the call.
 * @return      Owned account record or protocol error.
 * @throws      std::bad_alloc If allocation fails.
 */
[[nodiscard]] auto decodeAccount(const Response& response) -> std::expected<Account, Error>;

/*!
 * @brief       Synchronous client for the Kavenegar REST API.
 * @details     Owns the credential and transport. Input views are borrowed only during a call.
 *              Returned envelopes and errors own their data. All operations are synchronous.
 *              Allocation failures and exceptions from custom transports propagate unchanged.
 * @par         Thread safety
 *              Independent clients share no request state. Concurrent use of one client requires a
 *              thread-safe transport and no concurrent modification of the client.
 * @warning     Credentials, response bodies, and OTPs are sensitive. Do not log them.
 */
class Client final {
public:
    /*!
     * @brief       Constructs a client; invalid keys fail before any request.
     * @param       apiKey API credential, owned by the client.
     * @param       exchange Optional synchronous transport; empty selects libcurl.
     * @note        Invalid keys are reported before network I/O.
     */
    explicit Client(std::string apiKey, Transport exchange = {});

    /*!
     * @brief       Invokes a documented route with unencoded named parameters.
     * @param       endpoint Closed service endpoint identifier.
     * @param       parameters Unencoded named pairs; borrowed during the call.
     * @return      Validated envelope or local, transport, HTTP, protocol or API error.
     */
    [[nodiscard]] auto invoke(Endpoint endpoint, const Parameters& parameters = {}) const -> Result;

    /*!
     * @brief       Sends a message to 1–200 comma-separated recipients; POST is preferred.
     * @param       receptor Comma-separated recipient numbers; 1–200 recipients.
     * @param       message Nonempty UTF-8 SMS body.
     * @param       options Optional fields; local IDs must match recipients.
     * @param       method GET or POST; POST is preferred.
     * @return      Validated envelope or error; success does not guarantee delivery.
     * @warning     Sending can incur charges; do not blindly retry ambiguous failures.
     */
    [[nodiscard]] auto send(
        std::string_view receptor,
        std::string_view message,
        const SendOptions& options = {},
        Method method = Method::Post) const -> Result;

    /*!
     * @brief       Sends up to 200 different messages via JSON arrays in form fields.
     * @param       messages Borrowed sequence of 1–200 messages.
     * @param       options Parallel arrays must match message count.
     * @return      Owned validated envelope or recoverable error (see ErrorKind).
     * @warning     Sending can incur charges; no automatic retry is performed.
     */
    [[nodiscard]] auto sendArray(std::span<const Sms> messages, const BatchOptions& options = {})
        const -> Result;

    /*!
     * @brief       Sends an OTP using an existing verification template.
     * @param       receptor Recipient number.
     * @param       token Primary verification token.
     * @param       templateName Existing service template name.
     * @param       options Extra tokens and delivery settings.
     * @return      Owned validated envelope or recoverable error (see ErrorKind).
     * @warning     Tokens and recipient data are sensitive.
     */
    [[nodiscard]] auto verify(
        std::string_view receptor,
        std::string_view token,
        std::string_view templateName,
        const VerifyOptions& options = {}) const -> Result;

    /*!
     * @brief       Retrieves delivery status for 1–500 positive message IDs.
     * @param       ids Borrowed sequence of 1–500 positive service IDs.
     * @return      Validated envelope or error; use decodeMessages to inspect records.
     */
    [[nodiscard]] auto status(std::span<const std::int64_t> ids) const -> Result;

    /*!
     * @brief       Retrieves status using local IDs; uses the documented conservative 500 limit.
     * @param       ids Borrowed sequence of 1–500 positive local IDs.
     * @return      Owned validated envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto statusByLocalId(std::span<const std::int64_t> ids) const -> Result;

    /*!
     * @brief       Retrieves message details for 1–500 positive message IDs.
     * @param       ids Borrowed sequence of 1–500 positive service IDs.
     * @return      Owned validated envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto select(std::span<const std::int64_t> ids) const -> Result;

    /*!
     * @brief       Cancels scheduled messages for 1–500 positive IDs.
     * @param       ids Borrowed sequence of 1–500 positive service IDs.
     * @return      Validated envelope or error; inspect per-message results.
     */
    [[nodiscard]] auto cancel(std::span<const std::int64_t> ids) const -> Result;

    /*!
     * @brief       Retrieves account information.
     * @return      Validated envelope or error; use decodeAccount for typed data.
     */
    [[nodiscard]] auto accountInfo() const -> Result;

    /*!
     * @brief       Lists delivery status by recipient and date.
     * @param       parameters Unencoded service parameters: receptor and startdate; optional enddate.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto statusByReceptor(const Parameters& parameters) const -> Result;

    /*!
     * @brief       Lists outgoing messages by date.
     * @param       parameters Unencoded service parameters: startdate; optional enddate and sender.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto selectOutbox(const Parameters& parameters) const -> Result;

    /*!
     * @brief       Lists the most recent outgoing messages.
     * @param       parameters Unencoded service parameters: optional pagesize (1–500) and sender.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto latestOutbox(const Parameters& parameters = {}) const -> Result;

    /*!
     * @brief       Counts outgoing messages.
     * @param       parameters Unencoded service parameters: startdate; optional enddate and status.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto countOutbox(const Parameters& parameters) const -> Result;

    /*!
     * @brief       Receives messages for a line.
     * @param       parameters Unencoded service parameters: linenumber and isread (0 or 1).
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto receive(const Parameters& parameters) const -> Result;

    /*!
     * @brief       Receives a page of incoming messages.
     * @param       parameters Unencoded service parameters: linenumber and isread; optional startdate, enddate and pagenumber.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto inboxPaged(const Parameters& parameters) const -> Result;

    /*!
     * @brief       Lists blocked numbers for a line.
     * @param       parameters Unencoded service parameters: linenumber; optional blockreason, startdate and pagenumber.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto blockedList(const Parameters& parameters) const -> Result;

    /*!
     * @brief       Adds blocked numbers to a line.
     * @param       parameters Unencoded service parameters: linenumber and receptor.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto blockedAdd(const Parameters& parameters) const -> Result;

    /*!
     * @brief       Removes blocked numbers from a line.
     * @param       parameters Unencoded service parameters: linenumber and receptor.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto blockedRemove(const Parameters& parameters) const -> Result;

    /*!
     * @brief       Checks blocked-number membership.
     * @param       parameters Unencoded service parameters: linenumber and receptor.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto blockedExists(const Parameters& parameters) const -> Result;

    /*!
     * @brief       Counts incoming messages.
     * @param       parameters Unencoded service parameters: startdate; optional enddate, linenumber and isread.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto countInbox(const Parameters& parameters) const -> Result;

    /*!
     * @brief       Lists verification templates.
     * @param       parameters Unencoded service parameters: optional page, apiKey and localId.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto templateList(const Parameters& parameters = {}) const -> Result;

    /*!
     * @brief       Clones a verification template.
     * @param       parameters Unencoded service parameters: newTemplateName and a sourceTemplateId or sourceTemplateName.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto cloneTemplate(const Parameters& parameters) const -> Result;

    /*!
     * @brief       Creates a verification template.
     * @param       parameters Unencoded service parameters: sourceType, sendMethod and name; see REST reference for optional fields.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto addTemplate(const Parameters& parameters) const -> Result;

    /*!
     * @brief       Updates a verification template.
     * @param       parameters Unencoded service parameters: templateId, sourceType, sendMethod and name; see REST reference for optional fields.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto updateTemplate(const Parameters& parameters) const -> Result;

    /*!
     * @brief       Gets a verification template.
     * @param       parameters Unencoded service parameters: id; optional apiKey and localId.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto getTemplate(const Parameters& parameters) const -> Result;

    /*!
     * @brief       Deletes a verification template.
     * @param       parameters Unencoded service parameters: id; optional apiKey and localId.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto deleteTemplate(const Parameters& parameters) const -> Result;

    /*!
     * @brief       Sends a text-to-speech call.
     * @param       parameters Unencoded service parameters: receptor and message; optional date, localid, repeat and tag.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto makeTts(const Parameters& parameters) const -> Result;

    /*!
     * @brief       Reads or changes account configuration.
     * @param       parameters Unencoded service parameters: optional apilogs, debugmode, defaultsender, mincreditalarm and resendfailed.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto accountConfig(const Parameters& parameters = {}) const -> Result;

    /*!
     * @brief       Lists uploaded media.
     * @param       parameters Unencoded service parameters: optional page and size.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto mediaList(const Parameters& parameters = {}) const -> Result;

    /*!
     * @brief       Gets media details.
     * @param       parameters Unencoded service parameters: id.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto mediaGet(const Parameters& parameters) const -> Result;

    /*!
     * @brief       Deletes an uploaded media item.
     * @param       parameters Unencoded service parameters: id.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto mediaDelete(const Parameters& parameters) const -> Result;

    /*!
     * @brief       Gets the Kavenegar server date.
     * @param       parameters Unencoded service parameters: empty; this route accepts no parameters.
     * @return      Owned validated service envelope or recoverable error (see ErrorKind).
     */
    [[nodiscard]] auto getDate(const Parameters& parameters = {}) const -> Result;

    /*!
     * @brief       Uploads an image or video in a multipart File field; maximum size is checked.
     * @param       upload Owned JPEG/GIF (up to 10 MiB) or MP4 (up to 20 MiB); moved into the request.
     * @return      Validated envelope or error; invalid media is rejected before I/O.
     */
    [[nodiscard]] auto uploadMedia(Upload upload) const -> Result;

private:
    [[nodiscard]] auto execute(
        Endpoint endpoint,
        const Parameters& parameters,
        std::optional<Method> method = {}) const -> Result;

    std::string m_apiKey;
    Transport m_transport;
};

}
