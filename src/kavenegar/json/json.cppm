/**
 * @file src/kavenegar/json/json.cppm
 * @brief Immutable JSON value interface and strict UTF-8 utilities.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

module;

#include <kavenegar/json.hpp>

/**
 * @module kavenegar.json
 * @brief Re-exports the canonical global-module public declarations.
 * @details No public entity is redeclared as a named-module-owned entity.
 */
export module kavenegar.json;

export namespace kavenegar::json {

using ::kavenegar::json::parse;

using ::kavenegar::json::quote;

using ::kavenegar::json::Type;

using ::kavenegar::json::validUtf8;

using ::kavenegar::json::Value;

}
