# Architecture and verification

Reference: [AI for Modern C++](https://github.com/thecompez/ai-for-modern-cpp),
previous revision `823bfd49e0f720629611b443ee8d555a21a0357a`; accepted authority
`6ba6dd966ea0a8f4032a5cf48766ccb03419c0de` (see the root policy lock). See [policy migration](POLICY_MIGRATION.md). This change follows module-first
declaration ownership (MOD-001–014), explicit recoverable errors (ERR-001),
resource lifetime (RES-001), target-local CMake (BLD-001–004), and native reflection
for actual metadata duplication (MDL-008). Full policy and formatting audit remains unverified.

## Boundaries

- `kavenegar.json` owns UTF-8 validation and immutable JSON values. No SDK or network dependency.
- `kavenegar.model` owns passive domain records and error/result contracts.
- `kavenegar.transport` owns HTTP exchange and libcurl. It returns raw HTTP data, not service success.
- `kavenegar.rest` owns the endpoint catalog, request validation and wire encoding.
- `kavenegar.codec` owns the service envelope and typed record mapping, including request options.
- `kavenegar.sdk` owns client orchestration; consumers import the facade.

REST and codec remain private CMake named-module file sets. Global-module public declarations
live exclusively in the intentional installed headers; the four public modules re-export those
entities. Public definitions attach to the global module in ordinary implementation TUs.
The compatibility boundary is an explicit consumer mode, not an internal header fallback.
See [consumer compatibility](COMPATIBILITY.md) for attachment and ABI decisions.

## Reflection decision

The implementation uses P2996 native reflection, P1306 expansion statements and P3491
static storage promotion. Field names are discovered from actual public aggregate members;
wire-name exceptions are declared on the fields with P3394 `WireName` annotations. The
endpoint enum owns the P3394 `RouteSpec` annotations; `buildRoutes()` derives the entire table.
Missing required fields and incompatible scalar types are recoverable protocol failures;
missing or null optional fields are genuinely absent. Unknown fields are ignored for forward
compatibility. Private client state is never reflected or serialized. A consteval enum traversal
checks route completeness and path uniqueness. No parallel handwritten route table is maintained. Each reflected request and response schema also
rejects duplicate wire names at compile time. The CTest architecture gate rejects forbidden
module imports and mismatched source-directory ownership. The native parser retains the earlier 8 MiB input,
64 nesting depth and 100,000 node limits, strict UTF-8 and duplicate-key rejection.

## Verification

Required level: V3 (public module graph, CMake and behavior). The previous C++23 commit
passed its CI; this is not evidence for the new C++26 implementation. The local environment
has GCC 14.2 and CMake 3.31.6 and cannot qualify native reflection. GCC 16.2+ and CMake 4.4+
are enforced; Debug/Release CI runs the five offline tests including reflection mapping and module-boundary validation.
The initial C++26 CI passed the feature probe but failed on reflection of a using-declaration.
The corrected implementation uses the owning qualified enum and an annotation probe.
The library compatibility migration passed the full clean V4 matrix at revision
`69cb4e132fe8a5d3a3be4a93808cef4ba6162226`, [CI run 49366506457](https://github.com/thecompez/Kavenegar/actions/runs/49366506457).
Both Debug and Release passed configure, full build, five producer tests, eight header
consumer tests, eight module consumer tests, two mixed consumer tests and three
expected-failure package checks. Release Doxygen HTML/XML and the Client index check passed.
Live service exchanges, Windows/macOS, parser fuzzing, packaging, specialized DTOs for all
endpoint responses, and full policy conformance remain NOT VERIFIED.

No secret credentials are used by tests. The Debian sid CI toolchain is moving, not an
immutable reproducible toolchain lock. libcurl is the sole direct runtime library dependency.

## Source and build hygiene migration

The previously qualified public declarations retain global-module attachment;
REST and codec retain named-module ownership. Their imports share one private
compatibility bridge. The public header file set is explicit, and CMake source
groups organize actual sources without changing generated BMI or synthetic
targets. CURL::libcurl is the sole external dependency target. No JSON
dependency implementation header is compiled. See [compatibility](COMPATIBILITY.md).
