# Engineering decisions and verification

## Design baseline

Engineering reference: `thecompez/ai-for-modern-cpp`, revision
`823bfd49e0f720629611b443ee8d555a21a0357a`. The design applies module-first ownership,
RAII, explicit recoverable error results, immutable owning values, bounded input,
C++ standard-library headers in global module fragments, target-local CMake and tests.
The applicable policy families are architecture, C++ engineering, platform/build,
foundations, verification/delivery and governance; complete routed-policy and formatting
conformance has not been established.

C++23 is deliberately selected instead of the reference C++26 baseline because the verified
host has GCC 14.2. GCC 14.2 produced internal compiler errors with the separate JSON named
module; the SDK retains one named module with independently compiled JSON and HTTPS units.
No textual public-header fallback is used. This decision should be revisited when a newer
compiler is qualified.

Only libcurl remains as a direct external dependency. System distributions supply libcurl
and its TLS dependencies and security updates. No custom TLS or cryptography is implemented.

## JSON trust boundary

The native recursive-descent parser validates the whole UTF-8 input and JSON grammar,
escape sequences and surrogate pairs, rejects duplicate object keys, and rejects numbers
outside the supported signed/unsigned 64-bit or finite double range. The maximum input
is 8 MiB, nesting depth is 64 (root depth zero), and node count is 100,000. Object lookups
use an ordered map; child values share ownership of an immutable tree. JSON string quoting
preserves valid UTF-8 and escapes control characters. The SDK does not promise arbitrary
precision numbers, unrestricted RFC 8259 inputs or a general-purpose mutable JSON library.
The parser is new code; independent fuzzing and security review are not yet verified.

## Verification (V3 scope)

Local configuration: Linux, GCC 14.2, CMake 3.31.6, Ninja, libcurl 8.10.1.
Run the root README commands. The three offline test executables cover request routing for
32 REST operations, envelope errors, input validation, Unicode and JSON boundary cases.
The network transport is compiled and linked; actual production HTTP exchanges, Windows,
macOS, C++26, formatting audit, specialized DTOs for all endpoints and binary packaging
remain NOT VERIFIED. Tests do not use real credentials or send messages.
