# Kavenegar C++ SDK

Module-first synchronous C++ SDK for the [Kavenegar REST API](https://kavenegar.com/rest.html).
The SDK uses only standard C++ for request construction, JSON and data modeling. Its sole direct
external library dependency is libcurl, for HTTPS/TLS. There is no bundled vendor code, legacy
header API, RapidJSON or Boost. This is a breaking source migration; existing users must adopt the module API.

## Build

CMake 3.30+, Ninja, a C++23 named-module-capable compiler and standard library with
`std::expected`, and libcurl 7.85+ are required. The verified compiler is GCC 14.2.
On Debian trixie, install `g++`, `cmake`, `ninja-build`, `libcurl4-openssl-dev` and `pkg-config`.

```sh
cmake -S . -B out/debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build out/debug --parallel
ctest --test-dir out/debug --output-on-failure --no-tests=error
```

For source integration, use `add_subdirectory(Kavenegar)` and link `Kavenegar::Sdk`.
Binary installation and compiler-specific BMI distribution are not provided.

## Usage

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
    return kavenegar::sdk::decodeAccount(*result) ? 0 : 3;
}
```

Use `client.send(receptor, message)` or `client.verify(receptor, token, templateName)` to
send potentially billable messages. Never commit keys or log URLs, raw requests or responses.

## Architecture

- `src/kavenegar/sdk.cppm`: public named module; request, response and JSON contracts.
- `src/kavenegar/sdk.cpp`: REST route ownership, validation, encoding and DTO decoding.
- `src/kavenegar/json.cpp`: bounded native JSON parser and string serialization.
- `src/kavenegar/curl_transport.cpp`: isolated libcurl transport, RAII, TLS and timeouts.
- `tests/`: independent offline contract, REST route and JSON regression tests.

[REST endpoints and contracts](docs/API.md) · [Engineering decisions](docs/ENGINEERING.md)

MIT license. The CMake version 1.0.0 is a candidate version, not a published release or tag.
