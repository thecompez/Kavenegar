# Usage examples

**English** | [فارسی](README.fa.md)

C++26 with GCC 16.2+, CMake 4.4+, Ninja and libcurl. No external JSON library.

## Offline (no account, no network)

```sh
cmake -S . -B out/demo -G Ninja -DCMAKE_CXX_COMPILER=g++-16 -DKAVENEGAR_BUILD_EXAMPLES=ON
cmake --build out/demo
./out/demo/examples/kavenegar_offline
```

[offline.cpp](offline.cpp) demonstrates send, OTP, batch, status, typed account
decoding, validation failure and injectable transport. Its responses are fixtures,
not evidence of successful live delivery.

## Live (explicit operator action)

Set `KAVENEGAR_API_KEY` securely in your environment (never commit or log it).
`./out/demo/examples/kavenegar_live account` reads account credit.

For `send`, set `KAVENEGAR_RECEPTOR`, `KAVENEGAR_MESSAGE`, and optionally
`KAVENEGAR_SENDER`. For `verify`, set `KAVENEGAR_RECEPTOR`, `KAVENEGAR_TOKEN`
and `KAVENEGAR_TEMPLATE` (an approved service template). Set
`KAVENEGAR_CONFIRM_SEND=YES` only when you intend to send a chargeable request
to an authorized recipient. Run `kavenegar_live send` or `kavenegar_live verify`.
No automatic retries or secret logging. Live commands are never executed by CI.

## Independent installed package

```sh
cmake --install out/demo --prefix "$PWD/out/install"
cmake -S examples -B out/example-consumer -G Ninja \
    -DCMAKE_CXX_COMPILER=g++-16 -DCMAKE_PREFIX_PATH="$PWD/out/install"
cmake --build out/example-consumer
ctest --test-dir out/example-consumer --output-on-failure
```

The same source files are used in the producer build and the independent consumer.
See [API.md](../docs/API.md) for the other REST operations.

## Include-based consumer

```cpp
#include <kavenegar/client.hpp>

auto main() -> int
{
    const kavenegar::sdk::Client client{""};
    const auto result = client.accountInfo();
    return !result && result.error().kind ==
        kavenegar::sdk::ErrorKind::InvalidInput ? 0 : 1;
}
```

No network is needed: the empty key is rejected locally. Find the Headers
component and link `Kavenegar::Headers`. The qualified GCC/CMake configuration
discovers the guarded import itself. C++26 and module scanning remain required.

Examples use `import kavenegar;`; the original `import kavenegar.sdk;` and all four include paths remain available.
