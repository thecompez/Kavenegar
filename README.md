# Kavenegar C++26 SDK

Native-module synchronous SDK for the [Kavenegar REST API](https://kavenegar.com/rest.html).
The only direct external library is libcurl for HTTPS/TLS. JSON parsing, encoding, DTO
mapping and compile-time route validation are implemented in standard C++.
Native C++26 static reflection and P3394 annotations are mandatory. Public declarations are owned by named modules. Optional headers only import those modules; no older-language or module-free fallback.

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
`import kavenegar.sdk;`. Or link `Kavenegar::Headers` and
`#include <kavenegar/client.hpp>` with consumer module scanning enabled.

Installed static package (2.0.0 native-ownership candidate; verification tracked in the roadmap):

```sh
cmake --install out/debug --prefix /path/to/sdk
```

```cmake
find_package(Kavenegar 2.0.0 EXACT CONFIG REQUIRED COMPONENTS Headers)
target_link_libraries(my_app PRIVATE Kavenegar::Headers)
# For named imports, request COMPONENTS Modules and link Kavenegar::Sdk instead.
```

Use the producer's compiler version, architecture, libstdc++ ABI and compatible
build flags. Module interface sources and CMake metadata are installed, not portable
BMIs. See [consumer compatibility](docs/COMPATIBILITY.md) for limitations.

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
kavenegar.sdk (owns Client; re-exports model and transport)
  -> kavenegar.model (owns DTOs and reflected route schemas)
  -> kavenegar.transport (owns injectable HTTPS contract)
       -> kavenegar.model -> kavenegar.json (owns Value)
  implementation -> private kavenegar.rest and kavenegar.codec
                     -> kavenegar.transport
```

The transport's raw HTTP response is deliberately distinct from a validated API response.
The codec uses `std::meta::nonstatic_data_members_of`, `identifier_of`, splices and
expansion statements for response DTOs and optional request fields. Every endpoint enumerator owns its route annotation; the route table is derived at compile time.
Field-name overrides are also annotations attached to model declarations. The reflected field map also
rejects duplicate wire names at compile time. The architecture test enforces allowed imports.

## API documentation

Configure with `-DKAVENEGAR_BUILD_DOCS=ON` (requires Doxygen and Graphviz), then:

```sh
cmake --build out/debug --target kavenegar_docs
```

HTML output: `out/debug/docs/html/index.html`. XML output is generated as well.
Warnings are treated as documentation failures. File headers include ownership, MIT licensing
and module responsibility; public operation contracts describe lifetimes, errors and side effects.

Do not log keys, request URLs, or raw response bodies. Sending messages can incur charges.

[REST API contracts](docs/API.md) · [Engineering decisions](docs/ENGINEERING.md) · [Roadmap](docs/ROADMAP.md) · [Execution state](docs/EXECUTION_STATE.md)

MIT license. This branch is a migration candidate, not a published release.

The repository's source organization is described in [engineering](docs/ENGINEERING.md).
The installed public headers are import-only wrappers. This is an intentionally incompatible ABI candidate; rebuild all consumers, do not mix old and new binaries. The previously qualified textual interface remains on modernize/cpp26-sdk.
