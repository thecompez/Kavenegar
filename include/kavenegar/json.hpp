/**
 * @file include/kavenegar/json.hpp
 * @brief Import-based convenience header for kavenegar.json.
 * @details Include at global namespace scope after a direct import of the owning
 * module in the consuming translation unit. GCC/CMake dependency scanning does
 * not discover imports nested in headers. This is not a textual API.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

#ifndef KAVENEGAR_JSON_HPP
#define KAVENEGAR_JSON_HPP

import kavenegar.json;

#endif // KAVENEGAR_JSON_HPP
