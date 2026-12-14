# Public consumer contract

## Decision (MOD-015–030)

Kavenegar is a public SDK, not an internal application. Textual consumers may
link a compiled archive without module dependency scanning. The existing
C++26 import surface is retained; the legacy pre-rewrite Kavenegar API is not
silently restored because its signatures and semantics differ.

| Mode | Entry point | CMake target |
|---|---|---|
| Textual | `#include <kavenegar/client.hpp>` | `Kavenegar::Headers` |
| Named modules | `import kavenegar.sdk;` | `Kavenegar::Sdk` |
| Mixed | Distinct include/import TUs in one program | `Kavenegar::Sdk` |

Public constituent headers are json.hpp, model.hpp and transport.hpp; corresponding
named modules are kavenegar.json, kavenegar.model and kavenegar.transport.
All four include/import surfaces and mixed mode (separate TUs plus include-before-import
in one TU) passed independent relocated static-package verification on GCC 16.2.0,
CMake 4.4.5, Debian sid Linux x86-64, with default libstdc++ ABI in Debug and Release.
Other compiler/standard-library combinations and import-before-include in one TU are not qualified.

## Ownership, ODR and ABI (MOD-016)

The canonical public class, enum, alias, and function declarations are attached
to the global module. Header guards and identical token definitions satisfy
the ordinary multiple-TU declaration model. Named public module interfaces
include the canonical headers in their global module fragment and re-export
existing entities through using-declarations; they do not define copies.
The client, JSON value and curl transport definitions attach to the global
module in their owning ordinary implementation units. REST preparation and
reflection codecs retain private named-module ownership, and are not exported
or installed. Private REST and codec units import the private kavenegar.compat bridge; its
single global module fragment includes transport.hpp and transitive model/JSON declarations.
Public facades and the three global-module definition units retain intentional
header boundaries to preserve entity identity. The bridge is not their owner.

The archive containing implementation is linked once, and module facades
contain no duplicate implementation. Existing namespace, public signatures,
defaults, annotations, error categories and behavior are unchanged. Mixed
consumption requires source-level ownership review plus type identity and
cross-TU ownership tests; successful linking alone is insufficient.

This is a pre-release ABI boundary change: formerly named-module-owned types
and functions may have compiler-specific mangled names. Rebuild all consumers
and discard old BMIs/archives. No binary compatibility with earlier commits
or across GCC versions, compilers, standard-library ABIs, or flags is promised.

## Packaging (BLD-020–023)

Static archives only. C++26 with native reflection/annotations, GCC 16.2+,
libstdc++ and libcurl >= 7.85. The installed package enforces matching compiler
ID/version, platform and architecture. Both producer and installed-package configure
check the default libstdc++ C++11 ABI (`_GLIBCXX_USE_CXX11_ABI=1`). Use matching build
configuration and compatible flags; do not override the ABI on individual targets. No
cross-compiler ABI, shared library, older C++ language or package-manager
support is claimed. Header consumers use the Headers component; installed
module consumers require CMake 4.4+ and Ninja and explicitly select Modules.
Public module sources and CMake metadata are installed; no portable BMI claim.
CURL::libcurl is the sole curl integration, resolved by the installed package.
The qualified setup uses the system shared libcurl with a static SDK;
other curl linkage variants are not qualified. Private module interfaces, source implementations, tests and
credentials are not installed. The independent verifier relocates the install
prefix before discovery and exercises all existing offline contract tests in
each advertised mode, direct headers/imports, mixed-TU behavior and version,
ABI and unsupported-component rejection.

## Acceptance (VER-019–020)

Current verification status is in [ROADMAP.md](ROADMAP.md) and
[EXECUTION_STATE.md](EXECUTION_STATE.md). Windows/macOS, alternate compilers,
nondefault STL ABI, shared-library distribution, and live REST calls remain
outside the qualified matrix.

The complete advertised consumer matrix was requalified after the private bridge
and single curl-target migration at e920f2b (CI 49382222159). No change to
canonical public attachment, source-level signatures or supported mixing was made.
No new binary-compatibility promise is inferred.
