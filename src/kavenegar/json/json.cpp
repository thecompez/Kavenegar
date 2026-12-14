/**
 * @file src/kavenegar/json/json.cpp
 * @brief Bounded native JSON parser and Unicode string encoding.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

module;

#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

module kavenegar.json;

namespace kavenegar::json {

struct Node {
    using Array = std::vector<Node>;
    using Object = std::map<std::string, Node, std::less<>>;
    std::variant<
        std::monostate,
        bool,
        std::int64_t,
        std::uint64_t,
        double,
        std::string,
        Array,
        Object>
        data;
};

namespace {

constexpr std::size_t maxBytes{8 * 1024 * 1024};

constexpr std::size_t maxDepth{64};

constexpr std::size_t maxNodes{100000};

[[nodiscard]] auto isDigit(char ch) noexcept -> bool
{
    return ch >= '0' && ch <= '9';
}

void appendUtf8(std::string& text, std::uint32_t cp)
{
    if (cp <= 0x7f) {
        text += static_cast<char>(cp);
    } else if (cp <= 0x7ff) {
        text += static_cast<char>(0xc0 | (cp >> 6));
        text += static_cast<char>(0x80 | (cp & 0x3f));
    } else if (cp <= 0xffff) {
        text += static_cast<char>(0xe0 | (cp >> 12));
        text += static_cast<char>(0x80 | ((cp >> 6) & 0x3f));
        text += static_cast<char>(0x80 | (cp & 0x3f));
    } else {
        text += static_cast<char>(0xf0 | (cp >> 18));
        text += static_cast<char>(0x80 | ((cp >> 12) & 0x3f));
        text += static_cast<char>(0x80 | ((cp >> 6) & 0x3f));
        text += static_cast<char>(0x80 | (cp & 0x3f));
    }
}

class Parser final {
public:
    explicit Parser(std::string_view text) : m_text{text}
    {
    }

    [[nodiscard]] auto run() -> std::optional<Node>
    {
        auto node = value(0);
        skipSpace();
        if (!node || m_pos != m_text.size()) {
            return std::nullopt;
        }
        return node;
    }

private:
    [[nodiscard]] auto peek() const noexcept -> char
    {
        return m_pos < m_text.size() ? m_text[m_pos] : '\0';
    }

    void skipSpace() noexcept
    {
        while (peek() == ' ' || peek() == '\t' || peek() == '\r' || peek() == '\n') {
            ++m_pos;
        }
    }

    [[nodiscard]] auto take(char ch) noexcept -> bool
    {
        if (m_pos < m_text.size() && peek() == ch) {
            ++m_pos;
            return true;
        }
        return false;
    }

    [[nodiscard]] auto literal(std::string_view token) noexcept -> bool
    {
        if (!m_text.substr(m_pos).starts_with(token)) {
            return false;
        }
        m_pos += token.size();
        return true;
    }

    [[nodiscard]] auto hex4() noexcept -> std::optional<std::uint32_t>
    {
        if (m_text.size() - m_pos < 4) {
            return std::nullopt;
        }
        std::uint32_t result{};
        for (int i{}; i < 4; ++i) {
            const auto ch = m_text[m_pos++];
            std::uint32_t digit{};
            if (ch >= '0' && ch <= '9') {
                digit = static_cast<std::uint32_t>(ch - '0');
            } else if (ch >= 'a' && ch <= 'f') {
                digit = static_cast<std::uint32_t>(ch - 'a' + 10);
            } else if (ch >= 'A' && ch <= 'F') {
                digit = static_cast<std::uint32_t>(ch - 'A' + 10);
            } else {
                return std::nullopt;
            }
            result = (result << 4) | digit;
        }
        return result;
    }

    [[nodiscard]] auto string() -> std::optional<std::string>
    {
        if (!take('"')) {
            return std::nullopt;
        }
        std::string result;
        while (m_pos < m_text.size()) {
            const auto ch = m_text[m_pos++];
            if (ch == '"') {
                return result;
            }
            if (static_cast<unsigned char>(ch) < 0x20) {
                return std::nullopt;
            }
            if (ch != '\\') {
                result += ch;
                continue;
            }
            if (m_pos == m_text.size()) {
                return std::nullopt;
            }
            switch (m_text[m_pos++]) {
            case '"':
                result += '"';
                break;
            case '\\':
                result += '\\';
                break;
            case '/':
                result += '/';
                break;
            case 'b':
                result += '\b';
                break;
            case 'f':
                result += '\f';
                break;
            case 'n':
                result += '\n';
                break;
            case 'r':
                result += '\r';
                break;
            case 't':
                result += '\t';
                break;
            case 'u': {
                const auto first = hex4();
                if (!first) {
                    return std::nullopt;
                }
                auto cp = *first;
                if (cp >= 0xd800 && cp <= 0xdbff) {
                    if (!take('\\') || !take('u')) {
                        return std::nullopt;
                    }
                    const auto second = hex4();
                    if (!second || *second < 0xdc00 || *second > 0xdfff) {
                        return std::nullopt;
                    }
                    cp = 0x10000 + ((cp - 0xd800) << 10) + (*second - 0xdc00);
                } else if (cp >= 0xdc00 && cp <= 0xdfff) {
                    return std::nullopt;
                }
                appendUtf8(result, cp);
                break;
            }
            default:
                return std::nullopt;
            }
        }
        return std::nullopt;
    }

    [[nodiscard]] auto number() -> std::optional<Node>
    {
        const auto start = m_pos;
        const bool negative = take('-');
        if (!take('0')) {
            if (peek() < '1' || peek() > '9') {
                return std::nullopt;
            }
            while (isDigit(peek())) {
                ++m_pos;
            }
        }
        bool fraction = take('.');
        if (fraction) {
            if (!isDigit(peek())) {
                return std::nullopt;
            }
            while (isDigit(peek())) {
                ++m_pos;
            }
        }
        if (take('e') || take('E')) {
            fraction = true;
            if (!take('+')) {
                if (peek() == '-') {
                    ++m_pos;
                }
            }
            if (!isDigit(peek())) {
                return std::nullopt;
            }
            while (isDigit(peek())) {
                ++m_pos;
            }
        }
        const auto* begin = m_text.data() + start;
        const auto* end = m_text.data() + m_pos;
        if (fraction) {
            double result{};
            const auto [ptr, ec] = std::from_chars(begin, end, result);
            if (ec != std::errc{} || ptr != end || !std::isfinite(result)) {
                return std::nullopt;
            }
            return Node{result};
        }
        if (negative) {
            std::int64_t result{};
            const auto [ptr, ec] = std::from_chars(begin, end, result);
            if (ec != std::errc{} || ptr != end) {
                return std::nullopt;
            }
            return Node{result};
        }
        std::uint64_t result{};
        const auto [ptr, ec] = std::from_chars(begin, end, result);
        if (ec != std::errc{} || ptr != end) {
            return std::nullopt;
        }
        return Node{result};
    }

    [[nodiscard]] auto value(std::size_t depth) -> std::optional<Node>
    {
        if (depth > maxDepth || ++m_nodes > maxNodes) {
            return std::nullopt;
        }
        skipSpace();
        switch (peek()) {
        case 'n':
            return literal("null") ? std::optional{Node{}} : std::nullopt;
        case 't':
            return literal("true") ? std::optional{Node{true}} : std::nullopt;
        case 'f':
            return literal("false") ? std::optional{Node{false}} : std::nullopt;
        case '"': {
            auto result = string();
            return result ? std::optional{Node{std::move(*result)}} : std::nullopt;
        }
        case '[': {
            ++m_pos;
            Node::Array result;
            skipSpace();
            if (!take(']')) {
                do {
                    auto item = value(depth + 1);
                    if (!item) {
                        return std::nullopt;
                    }
                    result.push_back(std::move(*item));
                    skipSpace();
                } while (take(','));
                if (!take(']')) {
                    return std::nullopt;
                }
            }
            return Node{std::move(result)};
        }
        case '{': {
            ++m_pos;
            Node::Object result;
            skipSpace();
            if (!take('}')) {
                do {
                    skipSpace();
                    auto key = string();
                    skipSpace();
                    if (!key || !take(':')) {
                        return std::nullopt;
                    }
                    auto item = value(depth + 1);
                    if (!item || !result.emplace(std::move(*key), std::move(*item)).second) {
                        return std::nullopt;
                    }
                    skipSpace();
                } while (take(','));
                if (!take('}')) {
                    return std::nullopt;
                }
            }
            return Node{std::move(result)};
        }
        default:
            return number();
        }
    }

    std::string_view m_text;
    std::size_t m_pos{};
    std::size_t m_nodes{};
};

}

Value::Value(std::shared_ptr<const Node> node) : m_node(std::move(node))
{
}

auto Value::type() const noexcept -> Type
{
    if (!m_node) {
        return Type::Null;
    }
    switch (m_node->data.index()) {
    case 1:
        return Type::Boolean;
    case 2:
    case 3:
        return Type::Integer;
    case 4:
        return Type::Number;
    case 5:
        return Type::String;
    case 6:
        return Type::Array;
    case 7:
        return Type::Object;
    default:
        return Type::Null;
    }
}

auto Value::get(std::string_view key) const -> std::optional<Value>
{
    const auto* object = m_node ? std::get_if<Node::Object>(&m_node->data) : nullptr;
    if (!object) {
        return std::nullopt;
    }
    const auto it = object->find(key);
    if (it == object->end()) {
        return std::nullopt;
    }
    return Value{std::shared_ptr<const Node>{m_node, &it->second}};
}

auto Value::at(std::size_t index) const -> std::optional<Value>
{
    const auto* array = m_node ? std::get_if<Node::Array>(&m_node->data) : nullptr;
    if (!array || index >= array->size()) {
        return std::nullopt;
    }
    return Value{std::shared_ptr<const Node>{m_node, &(*array)[index]}};
}

auto Value::size() const noexcept -> std::size_t
{
    if (m_node) {
        if (const auto* array = std::get_if<Node::Array>(&m_node->data)) {
            return array->size();
        }
        if (const auto* object = std::get_if<Node::Object>(&m_node->data)) {
            return object->size();
        }
    }
    return 0;
}

auto Value::asString() const -> std::optional<std::string>
{
    const auto* value = m_node ? std::get_if<std::string>(&m_node->data) : nullptr;
    return value ? std::optional{*value} : std::nullopt;
}

auto Value::asInteger() const noexcept -> std::optional<std::int64_t>
{
    if (m_node) {
        if (const auto* value = std::get_if<std::int64_t>(&m_node->data)) {
            return *value;
        }
        if (const auto* value = std::get_if<std::uint64_t>(&m_node->data);
            value &&
            *value <= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
            return static_cast<std::int64_t>(*value);
        }
    }
    return std::nullopt;
}

auto Value::asNumber() const noexcept -> std::optional<double>
{
    const auto* value = m_node ? std::get_if<double>(&m_node->data) : nullptr;
    return value ? std::optional{*value} : std::nullopt;
}

auto Value::asBoolean() const noexcept -> std::optional<bool>
{
    const auto* value = m_node ? std::get_if<bool>(&m_node->data) : nullptr;
    return value ? std::optional{*value} : std::nullopt;
}

auto parse(std::string_view text) -> std::optional<Value>
{
    if (text.empty() || text.size() > maxBytes || !validUtf8(text)) {
        return std::nullopt;
    }
    auto node = Parser{text}.run();
    if (!node) {
        return std::nullopt;
    }
    return Value{std::make_shared<const Node>(std::move(*node))};
}

auto validUtf8(std::string_view text) noexcept -> bool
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

auto quote(std::string_view value) -> std::optional<std::string>
{
    if (!validUtf8(value)) {
        return std::nullopt;
    }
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

}
