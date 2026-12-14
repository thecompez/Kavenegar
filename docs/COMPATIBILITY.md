# Native consumer contract (MOD-015–030)

This separate 2.0.0 development candidate implements the native-first design
requested by the owner. The previously accepted 1.0.0 branch
`modernize/cpp26-sdk` remains unchanged. This branch does not replace that
consumer contract or claim compatibility with its binaries.

| Mode | Entry point | Target |
|---|---|---|
| Native import | `import kavenegar.sdk;` | `Kavenegar::Sdk` |
| Import-based header | `#include <kavenegar/client.hpp>` | `Kavenegar::Headers` |
| Mixed import and include | same-module types, separate translation units | `Kavenegar::Sdk` |

All three modes require C++26 native reflection, matching producer toolchain,
CMake 4.4+ and Ninja module scanning. Include syntax does not imply
independently textual consumption. All four headers contain only guarded
imports. Independent textual/older-standard consumers remain on the old
branch. Native header and mixed consumption are acceptance candidates until
the independent installed tests pass. No cross-version type identity or binary
compatibility is promised. Never link both package variants into one program.

The four public named modules own declarations at their original namespaces;
JSON, transport and Client nontrivial definitions reside in their owning
module implementation units. REST and codec own private contracts and import
transport/model/JSON through their actual owners. No compatibility bridge or
duplicate public declaration is used. Public interfaces do not export private
modules. One static archive owns all implementation. The package resolves
CURL::libcurl and exports the full public module source closure and optional
import-based headers; private module interfaces are excluded.

Package version is 2.0.0 to distinguish the changed ownership/ABI from 1.0.0.
The version is a development candidate, not a release. Use matching compiler,
platform, architecture and default libstdc++ ABI. Windows, macOS, shared SDK,
static curl, other compilers, package managers and live REST are not qualified.
See [execution checkpoint](EXECUTION_STATE.md) for exact evidence.
