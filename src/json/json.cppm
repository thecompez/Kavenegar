/*!
 * @file        json.cppm
 * @brief       This file is part of the Kavenegar C++ SDK.
 * @details     Owns the immutable JSON value API and UTF-8 utilities.
 *              Child values share ownership of the parsed tree; input text
 *              is not retained. Parsing and encoding remain in the implementation.
 *
 * @author      <a href='https://github.com/thecompez'>Kambiz Asadzadeh</a>
 * @since       2.0.0
 * @copyright   Copyright (c) 2019 Kambiz Asadzadeh
 * @license     https://github.com/thecompez/Kavenegar/blob/main/LICENSE
 */

module;

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

/*!
 * @module      kavenegar.json
 * @brief       Canonical named-module owner of the json API.
 */
export module kavenegar.json;

namespace kavenegar::json {

struct Node;

}

export namespace kavenegar::json {

/*! JSON types without implicit conversion between integer and floating-point values. */
enum class Type {
    Null,    ///< JSON null.
    Boolean, ///< JSON true or false.
    Integer, ///< Representable signed 64-bit integer.
    Number,  ///< Finite number represented as double.
    String,  ///< UTF-8 string.
    Array,   ///< Ordered values.
    Object   ///< Unique named members.
};

/*! Immutable JSON value. Child values share ownership of the parsed tree; no input string is retained. */
class Value final {
public:
    /*! Constructs JSON null. */
    Value() = default;

    /*!
     * @brief       Returns the actual JSON type.
     * @return      Actual JSON type; null for a default-constructed value.
     */
    [[nodiscard]] auto type() const noexcept -> Type;

    /*!
     * @brief       Returns a member, or no value for an absent key or incompatible type.
     * @param       key Case-sensitive member name.
     * @return      Owning child handle or no value for absent key or wrong type.
     */
    [[nodiscard]] auto get(std::string_view key) const -> std::optional<Value>;

    /*!
     * @brief       Returns an array element, or no value for an invalid index or type.
     * @param       index Zero-based array index.
     * @return      Owning child handle or no value for invalid index or type.
     */
    [[nodiscard]] auto at(std::size_t index) const -> std::optional<Value>;

    /*!
     * @brief       Returns the number of members or elements, or zero for a scalar.
     * @return      Array length, object member count, or zero for scalar.
     */
    [[nodiscard]] auto size() const noexcept -> std::size_t;

    /*!
     * @brief       Returns an owned string without coercion.
     * @return      Owned string or no value if not a string.
     * @throws      std::bad_alloc If the string copy cannot be allocated.
     */
    [[nodiscard]] auto asString() const -> std::optional<std::string>;

    /*!
     * @brief       Returns a signed 64-bit integer if representable.
     * @return      Signed 64-bit integer or no value for other types.
     */
    [[nodiscard]] auto asInteger() const noexcept -> std::optional<std::int64_t>;

    /*!
     * @brief       Returns a finite floating-point value, without integer coercion.
     * @return      Finite double or no value for other types.
     */
    [[nodiscard]] auto asNumber() const noexcept -> std::optional<double>;

    /*!
     * @brief       Returns a boolean without coercion.
     * @return      Boolean value or no value for other types.
     */
    [[nodiscard]] auto asBoolean() const noexcept -> std::optional<bool>;

private:
    explicit Value(std::shared_ptr<const Node> node);

    std::shared_ptr<const Node> m_node;

    friend auto parse(std::string_view text) -> std::optional<Value>;
};

/*!
 * @brief       Parses one complete, bounded RFC 8259 JSON value.
 * @param       text Borrowed bytes; input is not retained.
 * @return      An immutable owning value or no value for invalid input.
 * @details     Rejects duplicate keys, invalid UTF-8, unrepresentable numbers, and inputs
 *              exceeding 8 MiB, 64 nesting levels or 100,000 nodes.
 * @throws      std::bad_alloc If allocation fails.
 */
[[nodiscard]] auto parse(std::string_view text) -> std::optional<Value>;

/*!
 * @brief       Validates UTF-8, including scalar range, shortest form and surrogate exclusions.
 * @param       text Borrowed byte sequence.
 * @return      True only for well-formed UTF-8.
 */
[[nodiscard]] auto validUtf8(std::string_view text) noexcept -> bool;

/*!
 * @brief       Encodes a JSON string literal. Returns no value for invalid UTF-8.
 * @param       text Borrowed UTF-8 bytes.
 * @return      Owned JSON string literal or no value for invalid UTF-8.
 * @throws      std::bad_alloc If allocation fails.
 */
[[nodiscard]] auto quote(std::string_view text) -> std::optional<std::string>;

}
