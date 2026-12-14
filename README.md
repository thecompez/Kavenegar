# Kavenegar C++26 SDK

Module-first synchronous SDK for the [Kavenegar REST API](https://kavenegar.com/rest.html).
The only direct external library is libcurl for HTTPS/TLS. JSON parsing, encoding, DTO
mapping and compile-time route validation are implemented in standard C++.
Native C++26 static reflection is mandatory; no legacy headers, fake reflection or C++23 fallback.

## Build

Requires GCC 16.2+ with `-freflection`, CMake 4.4+, Ninja and libcurl 7.85+.
The configure step compiles and links a native reflection probe; an unsupported toolchain
fails explicitly. Debian sid CI installs GCC 16 and builds Debug and Release.

```sh
cmake -S . -B out/debug -G Ninja -DCMAKE_CXX_COMPILER=g++-16 -DCMAKE_BUILD_TYPE=Debug
cmake --build out/debug --parallel
ctest --test-dir out/debug --output-on-failure --no-tests=error
```

Source integration: `add_subdirectory(Kavenegar)`, link `Kavenegar::Sdk`, and
`import kavenegar.sdk;`. Compiler-specific BMI distribution is not provided.

```cpp
#include <cstdlib>

import kavenegar.sdk;

int main()
{
    const auto* key = std::getenv("KAVENEGAR_API_KEY");
    if (!key) {
        return 1;
    }
    const kavenegar::sdk::Client client{key};
    const auto response = client.accountInfo();
    if (!response) {
        return 2;
    }
    return kavenegar::sdk::decodeAccount(*response) ? 0 : 3;
}
```

## Architecture

```text
kavenegar.sdk (facade / orchestration)
  -> kavenegar.rest (private REST routes and validation)
  -> kavenegar.codec (private reflection-based wire mapping)
  -> kavenegar.transport (raw HTTPS exchange)
  -> kavenegar.model (DTOs, errors and response envelope)
       -> kavenegar.json (bounded native JSON)
```

The transport's raw HTTP response is deliberately distinct from a validated API response.
The codec uses `std::meta::nonstatic_data_members_of`, `identifier_of`, splices and
expansion statements for response DTOs and optional request fields. A consteval route check
ensures every JSON endpoint enum member has exactly one route. The reflected field map also
rejects duplicate wire names at compile time. The architecture test enforces allowed imports.

Do not log keys, request URLs, or raw response bodies. Sending messages can incur charges.

[REST API contracts](docs/API.md) · [Engineering decisions](docs/ENGINEERING.md)

MIT license. This branch is a migration candidate, not a published release.
