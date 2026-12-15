# Architecture and verification

Reference: [AI for Modern C++](https://github.com/thecompez/ai-for-modern-cpp),
previous revision `823bfd49e0f720629611b443ee8d555a21a0357a`; accepted authority
`18a1ad26374e67b23c104d8b88c95273bbc86c03` (see the root policy lock). See [policy migration](POLICY_MIGRATION.md). This change follows module-first
declaration ownership (MOD-001–014), explicit recoverable errors (ERR-001),
resource lifetime (RES-001), target-local CMake (BLD-001–004), and native reflection
for actual metadata duplication (MDL-008). Full unrelated policy conformance is not asserted.

## Historical boundaries (1.0.0)

- JSON, model, transport and client public contracts are owned by the canonical
  global-module headers. Their named module facades re-export those same entities.
- The ordinary JSON implementation owns UTF-8 validation and bounded immutable values.
- The transport implementation owns the libcurl HTTP exchange, not service success.
- `kavenegar.compat` is the private reachability bridge, not a declaration owner.
- `kavenegar.rest` owns request preparation, route materialization and validation.
- `kavenegar.codec` owns envelope validation and reflected record/option mapping.
- The global-module Client implementation orchestrates REST, codec and transport;
  the public `kavenegar.sdk` facade re-exports the client contract.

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
Live service exchanges, Windows/macOS, parser fuzzing, other package variants,
specialized DTOs for all endpoint responses, and full policy conformance remain NOT VERIFIED.

No secret credentials are used by tests. The Debian sid CI toolchain is moving, not an
immutable reproducible toolchain lock. libcurl is the sole direct runtime library dependency.

## Source and build hygiene migration

The previously qualified public declarations retain global-module attachment;
REST and codec retain named-module ownership. Their imports share one private
compatibility bridge. The public header file set is explicit, and CMake source
groups organize actual sources without changing generated BMI or synthetic
targets. CURL::libcurl is the sole external dependency target. No JSON
dependency implementation header is compiled. See [compatibility](COMPATIBILITY.md).

The hygiene gate passed at e920f2b, [CI 49382222159](https://github.com/thecompez/Kavenegar/actions/runs/49382222159):
clean Debug/Release, CMake codemodel, 46 SDK tests, six negative package checks,
Doxygen 1.17.0 including representative public module and function entries,
clang-format 18.1.3, native source-audit 1/1 self-test and 23-file layout gate.
The existing MIT LICENSE notice was retained; no inferred legal ownership
or year was introduced. Interactive IDE presentation and new compatibility
variants remain NOT VERIFIED. See [execution evidence](EXECUTION_STATE.md).

## Native ownership reconstruction candidate

Historical evidence above applies to the previous global-module package only.
This branch moves the canonical public declarations and their Doxygen into
json.cppm, model.cppm, transport.cppm and sdk.cppm, and attaches implementations
to their primary named modules. The prior compatibility bridge is removed.
Headers are guarded imports, not declaration owners. CMake builds one archive,
with an interface-only convenience target, and installs the public module closure.
The existing reflection annotations, route materialization and parser behavior
are retained. Independent requalification is required; do not inherit prior ABI
or consumer-mode claims. The prior accepted branch remains unchanged.

The first native candidate passed producer Debug/Release and layout but failed relocated import-only header dependency discovery (CI 49383633171). The wrappers were temporarily removed. At the owner's request, restore them with the explicit direct-import prerequisite required by GCC/CMake scanning. The prior independently textual branch remains available. Requalify the native and wrapper package modes and Doxygen.

## Final native package and dependency strategy

Native named modules own all public declarations. The installed header
wrappers import those owners; Kavenegar::Headers directly aliases Kavenegar::Sdk.
The intermediate INTERFACE target prevented CMake from scheduling a provider BMI.
CI 49470230016 proves native, wrapper and include-only consumption after relocation.
The older header/global-module architecture above is historical, not active.

Authority 21534aaec0063af4a8eb5efe502a98a7835a6dc3 adds BLD-024–026 and VER-021. The selected provider is
compatible installed libcurl >= 7.85 via CURL::libcurl. Qualified binary:
Debian sid system shared libcurl 8.24.0, GCC 16.2.0, Linux x86-64, default
libstdc++ ABI, Debug and Release. RequireCurlLink.cmake compiles/links real
curl_version_info, curl_easy_init and curl_easy_cleanup symbols at producer
and installed-consumer configure. This is representative C-linkage evidence,
not a universal C++ ABI guarantee. No dependency source integration, downloads,
package-manager fallback or global library changes. Static SDK link closure and
actual relocated examples pass. Static curl, other providers/platforms and
shared SDK are not qualified. Existing MIT notice retained; distribution-specific
dependency licensing review remains outside engineering acceptance.

## Responsibility-based source layout

Public include paths remain under include/kavenegar; source files live directly
in responsibility directories under src. The existing kavenegar.sdk owner is
in src/core. src/kavenegar.cppm re-exports it without moving entity ownership.
The five public interfaces are installed; private REST and codec are excluded.
All moved units retain their source bodies and reflection metadata, except the
corrected file path in the Doxygen header. No binary compatibility guarantee
is inferred merely from the physical move.

## Declaration documentation convention

Aligned `/*! ... */` blocks with `@` commands belong to declaration files (.hpp and .cppm). Ordinary .cpp files omit the repeated file block and standalone SPDX comment. The owner-approved MIT notice and full license remain in LICENSE, installed with the package. Doxygen's `license` alias expands to a license paragraph. Canonical public declarations retain their existing semantic contracts. Persian and English user guides are separate from English source documentation.
