#pragma once

#include <string>

// Textual compatibility boundary for the documented 0.6 SDK entry point.
namespace Kavenegar {

/** Legacy message-display values retained for source compatibility. */
enum MessageViewType {
    Direct = 0,
    Storage = 1,
    SimCard = 2,
    Software = 3
};

/** Legacy HTTP method names. */
enum class Method {
    POST,
    GET
};

/** Source-compatible adapter for the documented legacy send/getResult workflow. */
class KavenegarApi final {
public:
    /** Constructs the adapter with the selected HTTP method, sender and API key. */
    KavenegarApi(const Method& method, const std::string& senderLine, const std::string& apiKey);
    /** Returns the key. Never log this value. */
    [[nodiscard]] auto apiKey() const -> std::string;
    /** Sends an SMS. Throws std::runtime_error if no server response is available. */
    void send(const std::string& receptor, const std::string& message);
    /** Returns this instance's most recent raw response or an empty string on failure. */
    [[nodiscard]] auto getResult() -> std::string;
    /** Returns the last HTTP/API or transport code; zero means no code was available. */
    [[nodiscard]] auto getLastCode() const noexcept -> long;

private:
    Method m_method;
    std::string m_senderLine;
    std::string m_apiKey;
    std::string m_result{"Unknown"};
    long m_lastCode{};
};

}
