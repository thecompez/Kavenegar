module;

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

export module kavenegar.json;

namespace kavenegar::json {

struct Node;

}

export namespace kavenegar::json {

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
