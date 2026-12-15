/*!
 * @file        kavenegar.cppm
 * @brief       This file is part of the Kavenegar C++ SDK.
 * @details     Provides the stable public SDK entry point by re-exporting
 *              the existing native module-owned client contract.
 *
 *              Introduces no second declarations or ownership boundary.
 *
 * @author      <a href='https://github.com/thecompez'>Kambiz Asadzadeh</a>
 * @since       2.0.0
 * @copyright   Copyright (c) 2019 Kambiz Asadzadeh
 * @license     https://github.com/thecompez/Kavenegar/blob/main/LICENSE
 */

/*!
 * @module      kavenegar
 * @brief       Re-exports the existing SDK contract without changing entity ownership.
 */
export module kavenegar;

export import kavenegar.sdk;
