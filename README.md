# Kavenegar C++ SDK

A synchronous, module-first C++23 client for the [Kavenegar REST API](https://kavenegar.com/rest.html).
The SDK uses libcurl for HTTPS and Boost.JSON for validated JSON responses. No Qt runtime is required.

## Build

Requirements: CMake 3.28+, Ninja with module scanning support, a compiler and standard library
supporting C++23 named modules and `std::expected` (GCC 14.2 verified), libcurl 7.85+, and Boost
1.75+ with the JSON headers. The project compiles Boost.JSON's documented source integration
in one private translation unit; no vendor JSON types are exported.

```sh
cmake -S . -B out/debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build out/debug --parallel
ctest --test-dir out/debug --output-on-failure --no-tests=error
```

For Debian trixie, install `g++`, `cmake`, `ninja-build`, `libcurl4-openssl-dev`,
`libboost1.83-dev` and `pkg-config`. For source integration, use `add_subdirectory(Kavenegar)`
(or `add_subdirectory(modern)`) and link `Kavenegar::Modern`. This SDK uses source distribution;
compiler-specific module BMI installation and binary packaging are not provided.

## Modern API

```cpp
#include <cstdlib>
#include <string>
import kavenegar.sdk;

int main()
{
    const auto* key = std::getenv("KAVENEGAR_API_KEY");
    if (!key) {
        return 1;
    }
    const kavenegar::sdk::Client client{key};
    const auto result = client.accountInfo();
    if (!result) {
        return 2;
    }
    const auto account = kavenegar::sdk::decodeAccount(*result);
    return account ? 0 : 3;
}
```

To send a real, potentially billable SMS or OTP, use `client.send(receptor, message)` or
`client.verify(receptor, token, templateName)`. Keep keys outside the source tree.

See [SDK API, request contracts, migration notes and verification](modern/README.md).

## Compatibility

Link `KavenegarLib` (alias `Kavenegar::Legacy`) and include `<Kavenegar>` for the documented
0.6 `KavenegarApi` constructor, `send`, `apiKey` and `getResult` workflow. The adapter uses the
modern transport and keeps per-instance response state. It is source compatibility, not ABI
compatibility. Internal historical `Api`, `ApiException`, and `WebService::NetworkRequest`
are no longer supported library targets. Old source files and generated build artifacts are
retained in the repository for historical reference, but are not compiled by the current CMake.

Licensed under MIT; see [LICENSE](LICENSE).
