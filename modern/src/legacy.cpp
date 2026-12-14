#include "kavenegar.hpp"
#include <cstddef>
#include <cstdint>
#include <expected>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

import kavenegar.sdk;

namespace Kavenegar {

KavenegarApi::KavenegarApi(const Method& method, const std::string& senderLine,
                         const std::string& apiKey)
    : m_method{method}, m_senderLine{senderLine}, m_apiKey{apiKey}
{
}

auto KavenegarApi::apiKey() const -> std::string
{
    return m_apiKey;
}

void KavenegarApi::send(const std::string& receptor, const std::string& message)
{
    m_result.clear();
    m_lastCode = 0;
    const kavenegar::sdk::Client client{m_apiKey};
    kavenegar::sdk::SendOptions options;
    if (!m_senderLine.empty()) {
        options.sender = m_senderLine;
    }
    auto result = client.send(receptor, message, options,
        m_method == Method::GET ? kavenegar::sdk::Method::Get : kavenegar::sdk::Method::Post);
    if (result) {
        m_lastCode = result->apiStatus;
        m_result = std::move(result->body);
        return;
    }
    m_lastCode = result.error().apiStatus ? *result.error().apiStatus : result.error().code;
    m_result = std::move(result.error().responseBody);
    if (m_result.empty()) {
        throw std::runtime_error{"Kavenegar request failed without a server response"};
    }
}

auto KavenegarApi::getResult() -> std::string
{
    return m_result;
}

auto KavenegarApi::getLastCode() const noexcept -> long
{
    return m_lastCode;
}

}
