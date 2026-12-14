/**
 * @file tests/json_tests.cpp
 * @brief Native JSON parser regression and boundary tests.
 * @copyright Copyright (c) 2019 Kambiz Asadzadeh
 * @par License
 * MIT (see LICENSE in the repository root).
 */

// SPDX-License-Identifier: MIT

#include <cstdint>
#include <limits>
#include <optional>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

#if defined(KAVENEGAR_TEST_HEADERS)
#include <kavenegar/client.hpp>
#else
import kavenegar.sdk;
#endif

namespace {

void check(bool condition)
{
    if (!condition) {
        throw std::runtime_error{"JSON contract failure"};
    }
}

}

int main()
{
    using kavenegar::sdk::json::parse;
    using kavenegar::sdk::json::quote;
    using kavenegar::sdk::json::Type;
    const auto tree = parse(
        R"({"a":[null,true,false,-9223372036854775808,18446744073709551615,1.25e2,"\u0633\u0644\u0627\u0645 \ud83d\ude00"]})");
    check(tree.has_value());
    const auto array = tree->get("a");
    check(array && array->size() == 7);
    check(array->at(0)->type() == Type::Null);
    check(array->at(1)->asBoolean() == true);
    check(array->at(2)->asBoolean() == false);
    check(array->at(3)->asInteger() == std::numeric_limits<std::int64_t>::min());
    check(array->at(4)->type() == Type::Integer && !array->at(4)->asInteger());
    check(array->at(5)->asNumber() == 125.0);
    check(array->at(6)->asString() == "سلام 😀");
    std::string source{"سلام \"\\\n"};
    source += '\0';
    const auto escaped = quote(source);
    check(escaped && parse(*escaped)->asString() == source);
    for (const std::string_view bad :
         {"",
          " ",
          "01",
          "-",
          "1.",
          "1e",
          "1e+",
          "+1",
          "NaN",
          "1e999",
          "18446744073709551616",
          "-9223372036854775809",
          "[1,]",
          "{\"x\":1,}",
          "{\"x\":1,\"\\u0078\":2}",
          "true false",
          "\"\\uD800\"",
          "\"\\uDC00\"",
          "\"\\uD800\\u0041\"",
          "\"\\x\"",
          "\"\n\""}) {
        check(!parse(bad));
    }
    check(!parse(std::string(66, '[') + "0" + std::string(66, ']')));
    check(!parse(std::string{"\"\xc0\x80\""}));
    check(!quote(std::string{"\xed\xa0\x80"}));
    check(!parse(std::string{"null\0", 5}));
    check(!parse(std::string(8 * 1024 * 1024 + 1, ' ')));
    std::string tooMany{"["};
    for (std::size_t i{}; i < 100000; ++i) {
        if (i != 0) {
            tooMany += ',';
        }
        tooMany += '0';
    }
    tooMany += ']';
    check(!parse(tooMany));
    auto held = parse("{\"x\":[1]}")->get("x");
    check(held && held->at(0)->asInteger() == 1);
}
