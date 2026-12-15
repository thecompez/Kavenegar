# Kavenegar C++26 SDK

**English** | [فارسی](README.fa.md)

Native-module synchronous SDK for the [Kavenegar REST API](https://kavenegar.com/rest.html).
The only direct external library is libcurl for HTTPS/TLS. JSON parsing, encoding, DTO
mapping and compile-time route validation are implemented in standard C++.
Native C++26 static reflection and P3394 annotations are mandatory. Public declarations are owned by named modules. Four optional import-based headers retain the include paths; there is no older-language/module-free fallback.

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
`import kavenegar;`.

Installed static package (2.0.0 native ownership; qualified on GCC 16.2.0 / CMake 4.4.5 / Linux x86-64):

```sh
cmake --install out/debug --prefix /path/to/sdk
```

```cmake
find_package(Kavenegar 2.0.0 EXACT CONFIG REQUIRED COMPONENTS Modules)
target_link_libraries(my_app PRIVATE Kavenegar::Sdk)
```

Use the producer's compiler version, architecture, libstdc++ ABI and compatible
build flags. Module interface sources and CMake metadata are installed, not portable
BMIs. See [consumer compatibility](docs/COMPATIBILITY.md) for limitations.

```cpp
#include <cstdlib>

import kavenegar;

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

The root facade `kavenegar` re-exports `kavenegar.sdk`; existing imports and
public include paths remain supported. Sources are grouped by responsibility
under `src/`, with the Client owner in `src/core/`.

```text
kavenegar (root facade)
  -> kavenegar.sdk (owns Client; re-exports model and transport)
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
Warnings are treated as documentation failures. Declaration files use aligned Doxygen blocks
with module responsibility and verified licensing information. Implementation sources omit file
boilerplate. Public contracts describe lifetimes, errors and side effects.

Do not log keys, request URLs, or raw response bodies. Sending messages can incur charges.

[REST API contracts](docs/API.md) · [Engineering decisions](docs/ENGINEERING.md) · [Roadmap](docs/ROADMAP.md) · [Execution state](docs/EXECUTION_STATE.md)

MIT license. Version 2.0.0 is verified in the documented configuration; no release has been published.

The repository's source organization is described in [engineering](docs/ENGINEERING.md).
## Import-based headers

The four headers in `include/kavenegar/` contain only guarded imports. With
the qualified GCC 16.2 / CMake 4.4 toolchain, use either `import kavenegar;`
or ordinary include syntax:

```cpp
#include <kavenegar/client.hpp>
```

```cmake
find_package(Kavenegar 2.0.0 EXACT CONFIG REQUIRED COMPONENTS Headers)
target_link_libraries(my_app PRIVATE Kavenegar::Headers)
```

Headers directly aliases Sdk; no separate direct import is required.
Both modes require C++26 and module scanning, not independently textual or
module-free compatibility. The previous textual C++26 package is preserved at historical revision
[`16e2dc6`](https://github.com/thecompez/Kavenegar/tree/16e2dc67924e854cc2d1614afc71edd96436fcc5). Rebuild all consumers; do not mix 1.0.0 and 2.0.0 binaries.

## Usage examples

See [examples/README.md](examples/README.md). Examples build with tests by default;
set `-DKAVENEGAR_BUILD_EXAMPLES=ON` explicitly to enable them. The offline example
uses a fake transport and never contacts the service. Live commands require an API
key in the environment and explicit confirmation for chargeable requests.
